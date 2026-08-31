#include "MainWindow.hpp"

#include <QAction>
#include <QDockWidget>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QMenuBar>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVariant>
#include <QVBoxLayout>
#include <QList>

#include <algorithm>
#include <QWidget>

#include "erdflow/application/commands/EntityCommands.hpp"
#include "erdflow/application/commands/RelationshipCommands.hpp"

namespace erdflow::desktop {
namespace {

using domain::conceptual::Attribute;
using domain::conceptual::AttributeKind;
using domain::conceptual::Entity;
using domain::conceptual::Relationship;

constexpr int kEntityIdRole = Qt::UserRole + 1;

QString attributeKindText(AttributeKind kind) {
    switch (kind) {
        case AttributeKind::Key: return QObject::tr("Key");
        case AttributeKind::PartialKey: return QObject::tr("Partial Key");
        case AttributeKind::Composite: return QObject::tr("Composite");
        case AttributeKind::Multivalued: return QObject::tr("Multivalued");
        case AttributeKind::Derived: return QObject::tr("Derived");
        case AttributeKind::Normal: break;
    }
    return QObject::tr("Attribute");
}

/// A placeholder page for the stages that have no editor yet. It says plainly
/// what it is instead of imitating a working surface.
QWidget* makePlaceholder(const QString& title, const QString& subtitle) {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);

    auto* heading = new QLabel(title);
    QFont headingFont = heading->font();
    headingFont.setPointSize(headingFont.pointSize() + 6);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    heading->setAlignment(Qt::AlignCenter);

    auto* detail = new QLabel(subtitle);
    detail->setAlignment(Qt::AlignCenter);
    detail->setWordWrap(true);
    detail->setEnabled(false);

    layout->addWidget(heading);
    layout->addWidget(detail);
    return page;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      project_(idGenerator_.newProjectId(), domain::ProjectMetadata{}),
      commands_(application::CommandContext{project_, idGenerator_}) {
    project_.metadata().name = "Untitled";

    setWindowTitle(tr("ERDFlow — Untitled"));
    resize(1400, 900);

    buildWorkspace();
    buildDockPanels();
    buildMenus();
    buildToolBar();
    buildStatusBar();

    refreshFromModel();
}

MainWindow::~MainWindow() = default;

// --- Construction -----------------------------------------------------------

void MainWindow::buildWorkspace() {
    auto* container = new QWidget(this);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    workspace_ = new QStackedWidget(container);
    workspace_->addWidget(makePlaceholder(
        tr("Conceptual ERD"),
        tr("Entities created here appear in the Explorer.\n"
           "The interactive canvas arrives with the canvas engine.")));
    workspace_->addWidget(makePlaceholder(
        tr("Relational Schema"), tr("Generated from the conceptual model.")));
    workspace_->addWidget(makePlaceholder(
        tr("Table Design"), tr("Physical types, constraints and indexes.")));
    workspace_->addWidget(makePlaceholder(
        tr("SQL"), tr("Dialect-aware DDL generated from the physical design.")));
    workspace_->addWidget(makePlaceholder(
        tr("Data"), tr("Browse, sort and validate rows from a connected source.")));

    stageBar_ = new QTabBar(container);
    stageBar_->addTab(tr("Conceptual ERD"));
    stageBar_->addTab(tr("Relational Schema"));
    stageBar_->addTab(tr("Table Design"));
    stageBar_->addTab(tr("SQL"));
    stageBar_->addTab(tr("Data"));
    stageBar_->setDrawBase(true);
    stageBar_->setExpanding(false);

    layout->addWidget(workspace_, 1);
    layout->addWidget(stageBar_, 0);

    connect(stageBar_, &QTabBar::currentChanged, this, &MainWindow::onStageChanged);

    setCentralWidget(container);
}

void MainWindow::buildDockPanels() {
    auto* explorerDock = new QDockWidget(tr("Explorer"), this);
    explorerDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    explorer_ = new QTreeWidget(explorerDock);
    explorer_->setHeaderHidden(true);
    // Two entities must be selectable at once: that is how a relationship
    // is created without a modal entity picker.
    explorer_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    explorerDock->setWidget(explorer_);
    addDockWidget(Qt::LeftDockWidgetArea, explorerDock);

    connect(explorer_, &QTreeWidget::itemSelectionChanged,
            this, &MainWindow::onExplorerSelectionChanged);

    auto* propertiesDock = new QDockWidget(tr("Properties"), this);
    propertiesDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    properties_ = new QTreeWidget(propertiesDock);
    properties_->setColumnCount(2);
    properties_->setHeaderLabels({tr("Property"), tr("Value")});
    properties_->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    properties_->setRootIsDecorated(false);
    propertiesDock->setWidget(properties_);
    addDockWidget(Qt::RightDockWidgetArea, propertiesDock);
}

void MainWindow::buildMenus() {
    auto* fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(tr("&New Project"), QKeySequence::New, this, [] {});
    fileMenu->addAction(tr("&Open…"), QKeySequence::Open, this, [] {});
    fileMenu->addAction(tr("&Save"), QKeySequence::Save, this, [] {});
    fileMenu->addSeparator();
    fileMenu->addAction(tr("E&xit"), QKeySequence::Quit, this, &QWidget::close);

    auto* editMenu = menuBar()->addMenu(tr("&Edit"));
    undoAction_ = editMenu->addAction(tr("&Undo"), QKeySequence::Undo, this, &MainWindow::onUndo);
    redoAction_ = editMenu->addAction(tr("&Redo"), QKeySequence::Redo, this, &MainWindow::onRedo);
    editMenu->addSeparator();
    renameEntityAction_ =
        editMenu->addAction(tr("Re&name Entity…"), QKeySequence(Qt::Key_F2),
                            this, &MainWindow::onRenameEntity);
    deleteEntityAction_ =
        editMenu->addAction(tr("&Delete Entity"), QKeySequence::Delete,
                            this, &MainWindow::onDeleteEntity);

    auto* insertMenu = menuBar()->addMenu(tr("&Insert"));
    createEntityAction_ =
        insertMenu->addAction(tr("&Entity…"), QKeySequence(Qt::CTRL | Qt::Key_E),
                              this, &MainWindow::onCreateEntity);
    addAttributeAction_ =
        insertMenu->addAction(tr("&Attribute…"), QKeySequence(Qt::CTRL | Qt::Key_R),
                              this, &MainWindow::onAddAttribute);
    createRelationshipAction_ =
        insertMenu->addAction(tr("&Relationship…"), QKeySequence(Qt::CTRL | Qt::Key_L),
                              this, &MainWindow::onCreateRelationship);

    menuBar()->addMenu(tr("&Design"));
    menuBar()->addMenu(tr("&View"));
    menuBar()->addMenu(tr("&Convert"));
    menuBar()->addMenu(tr("E&xport"));

    auto* helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About ERDFlow"), this, [this] {
        statusBar()->showMessage(tr("ERDFlow — draw once, progressively refine."), 4000);
    });
}

void MainWindow::buildToolBar() {
    auto* toolBar = addToolBar(tr("Home"));
    toolBar->setMovable(false);
    toolBar->addAction(undoAction_);
    toolBar->addAction(redoAction_);
    toolBar->addSeparator();
    toolBar->addAction(createEntityAction_);
    toolBar->addAction(addAttributeAction_);
    toolBar->addAction(createRelationshipAction_);
    toolBar->addSeparator();
    toolBar->addAction(renameEntityAction_);
    toolBar->addAction(deleteEntityAction_);
}

void MainWindow::buildStatusBar() {
    messageLabel_ = new QLabel(tr("Ready"), this);
    zoomLabel_ = new QLabel(tr("100%"), this);

    statusBar()->addWidget(messageLabel_, 1);
    statusBar()->addPermanentWidget(zoomLabel_);
}

// --- Commands ---------------------------------------------------------------

void MainWindow::run(std::unique_ptr<application::Command> command,
                     const QString& failureContext) {
    const auto result = commands_.execute(std::move(command));
    if (!result.ok()) {
        statusBar()->showMessage(
            failureContext + QStringLiteral(": ")
                + QString::fromStdString(result.error().detail),
            6000);
    }
    refreshFromModel();
}

void MainWindow::onCreateEntity() {
    bool accepted = false;
    const QString name = QInputDialog::getText(this, tr("New Entity"), tr("Entity name:"),
                                               QLineEdit::Normal, tr("Entity"), &accepted);
    if (!accepted || name.trimmed().isEmpty()) return;

    run(std::make_unique<application::commands::CreateEntityCommand>(
            name.trimmed().toStdString()),
        tr("Could not create entity"));
}

void MainWindow::onRenameEntity() {
    const auto entityId = selectedEntityId();
    if (!entityId) return;

    const Entity* entity = project_.conceptualModel().findEntity(*entityId);
    if (entity == nullptr) return;

    bool accepted = false;
    const QString name =
        QInputDialog::getText(this, tr("Rename Entity"), tr("Entity name:"),
                              QLineEdit::Normal, QString::fromStdString(entity->name()),
                              &accepted);
    if (!accepted || name.trimmed().isEmpty()) return;

    run(std::make_unique<application::commands::RenameEntityCommand>(
            *entityId, name.trimmed().toStdString()),
        tr("Could not rename entity"));
}

void MainWindow::onDeleteEntity() {
    const auto entityId = selectedEntityId();
    if (!entityId) return;

    run(std::make_unique<application::commands::DeleteEntityCommand>(*entityId),
        tr("Could not delete entity"));
}

void MainWindow::onAddAttribute() {
    const auto entityId = selectedEntityId();
    if (!entityId) return;

    bool accepted = false;
    const QString name = QInputDialog::getText(this, tr("New Attribute"), tr("Attribute name:"),
                                               QLineEdit::Normal, tr("Attribute"), &accepted);
    if (!accepted || name.trimmed().isEmpty()) return;

    run(std::make_unique<application::commands::AddAttributeCommand>(
            *entityId, name.trimmed().toStdString()),
        tr("Could not add attribute"));
}

void MainWindow::onCreateRelationship() {
    const std::vector<domain::EntityId> selected = selectedEntityIds();
    if (selected.size() != 2) {
        statusBar()->showMessage(
            tr("Select exactly two entities to relate them."), 4000);
        return;
    }

    bool accepted = false;
    const QString name =
        QInputDialog::getText(this, tr("New Relationship"), tr("Relationship name:"),
                              QLineEdit::Normal, tr("Relates"), &accepted);
    if (!accepted || name.trimmed().isEmpty()) return;

    // Created as M:M with partial participation on both sides — the neutral
    // starting point. Cardinality and participation are then edited per side,
    // which is where they belong (DOMAIN_MODEL Invariant 5).
    using application::commands::ParticipantSpec;
    const auto side = [](const domain::EntityId& id) {
        return ParticipantSpec{id, domain::conceptual::Cardinality::Many,
                               domain::conceptual::Participation::Partial, {}};
    };

    run(std::make_unique<application::commands::CreateRelationshipCommand>(
            name.trimmed().toStdString(), side(selected[0]), side(selected[1])),
        tr("Could not create relationship"));
}

void MainWindow::onUndo() {
    const auto result = commands_.undo();
    if (!result.ok()) {
        statusBar()->showMessage(QString::fromStdString(result.error().detail), 4000);
    }
    refreshFromModel();
}

void MainWindow::onRedo() {
    const auto result = commands_.redo();
    if (!result.ok()) {
        statusBar()->showMessage(QString::fromStdString(result.error().detail), 4000);
    }
    refreshFromModel();
}

void MainWindow::onStageChanged(int index) {
    workspace_->setCurrentIndex(index);
    messageLabel_->setText(stageBar_->tabText(index));
}

void MainWindow::onExplorerSelectionChanged() {
    refreshProperties();
    refreshActionStates();
}

// --- Read-only projections --------------------------------------------------

std::vector<domain::EntityId> MainWindow::selectedEntityIds() const {
    std::vector<domain::EntityId> ids;

    for (const QTreeWidgetItem* item : explorer_->selectedItems()) {
        const QVariant stored = item->data(0, kEntityIdRole);
        if (!stored.isValid()) continue;  // a folder or attribute row

        auto parsed = domain::EntityId::parse(stored.toString().toStdString());
        if (parsed.ok()) ids.push_back(parsed.value());
    }
    return ids;
}

std::optional<domain::EntityId> MainWindow::selectedEntityId() const {
    const std::vector<domain::EntityId> ids = selectedEntityIds();
    if (ids.size() != 1) return std::nullopt;
    return ids.front();
}

void MainWindow::refreshFromModel() {
    refreshExplorer();
    refreshProperties();
    refreshActionStates();

    const QString title = QString::fromStdString(project_.metadata().name);
    setWindowTitle(tr("ERDFlow — %1%2").arg(title, commands_.isClean() ? QString() : "*"));
}

void MainWindow::refreshExplorer() {
    // Remember the selection so a rebuild does not silently drop the user's
    // place in the tree.
    const std::vector<domain::EntityId> previous = selectedEntityIds();

    explorer_->clear();

    auto* root = new QTreeWidgetItem(explorer_);
    root->setText(0, QString::fromStdString(project_.metadata().name) + ".erdx");
    root->setExpanded(true);

    auto* conceptual = new QTreeWidgetItem(root);
    conceptual->setText(0, tr("Conceptual Model"));
    conceptual->setExpanded(true);

    auto* entitiesNode = new QTreeWidgetItem(conceptual);
    entitiesNode->setText(0, tr("Entities"));
    entitiesNode->setExpanded(true);

    QList<QTreeWidgetItem*> reselect;

    for (const Entity* entity : project_.conceptualModel().entities()) {
        auto* item = new QTreeWidgetItem(entitiesNode);
        item->setText(0, QString::fromStdString(entity->name()));
        item->setData(0, kEntityIdRole, QString::fromStdString(entity->id().toString()));
        item->setExpanded(true);

        if (std::find(previous.begin(), previous.end(), entity->id()) != previous.end()) {
            reselect.append(item);
        }

        for (const Attribute& attribute : entity->attributes()) {
            auto* attributeItem = new QTreeWidgetItem(item);
            attributeItem->setText(0, QStringLiteral("%1  ·  %2")
                                          .arg(QString::fromStdString(attribute.name()),
                                               attributeKindText(attribute.kind())));
        }
    }

    auto* relationshipsNode = new QTreeWidgetItem(conceptual);
    relationshipsNode->setText(0, tr("Relationships"));
    relationshipsNode->setExpanded(true);

    for (const Relationship* relationship : project_.conceptualModel().relationships()) {
        auto* item = new QTreeWidgetItem(relationshipsNode);
        const QString cardinality = QString::fromStdString(relationship->cardinalityText());
        item->setText(0, cardinality.isEmpty()
                             ? QString::fromStdString(relationship->name())
                             : QStringLiteral("%1  ·  %2")
                                   .arg(QString::fromStdString(relationship->name()),
                                        cardinality));
    }

    for (QTreeWidgetItem* item : reselect) {
        item->setSelected(true);
    }
    if (!reselect.isEmpty()) {
        explorer_->setCurrentItem(reselect.last());
    }
}

void MainWindow::refreshProperties() {
    properties_->clear();

    const auto entityId = selectedEntityId();
    if (!entityId) return;

    const Entity* entity = project_.conceptualModel().findEntity(*entityId);
    if (entity == nullptr) return;

    const auto addRow = [this](const QString& key, const QString& value) {
        auto* row = new QTreeWidgetItem(properties_);
        row->setText(0, key);
        row->setText(1, value);
    };

    addRow(tr("Name"), QString::fromStdString(entity->name()));
    addRow(tr("Kind"), entity->kind() == domain::conceptual::EntityKind::Weak ? tr("Weak")
                                                                             : tr("Strong"));
    addRow(tr("Attributes"), QString::number(entity->attributes().size()));
    // The stable id is shown because it is the thing that survives renames,
    // conversions and regeneration (ADR-001 §16).
    addRow(tr("Identity"), QString::fromStdString(entity->id().toString()));
}

void MainWindow::refreshActionStates() {
    const bool hasSelection = selectedEntityId().has_value();

    renameEntityAction_->setEnabled(hasSelection);
    deleteEntityAction_->setEnabled(hasSelection);
    addAttributeAction_->setEnabled(hasSelection);
    createRelationshipAction_->setEnabled(selectedEntityIds().size() == 2);

    undoAction_->setEnabled(commands_.canUndo());
    redoAction_->setEnabled(commands_.canRedo());

    undoAction_->setText(commands_.canUndo()
                             ? tr("&Undo %1").arg(QString::fromStdString(commands_.undoText()))
                             : tr("&Undo"));
    redoAction_->setText(commands_.canRedo()
                             ? tr("&Redo %1").arg(QString::fromStdString(commands_.redoText()))
                             : tr("&Redo"));
}

} // namespace erdflow::desktop
