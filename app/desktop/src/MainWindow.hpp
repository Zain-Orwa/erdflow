// ERDFlow — Presentation (Qt 6)
//
// ROADMAP Phase 2. The desktop frame: menus, explorer, workspace, properties,
// stage bar, status bar.
//
// ADR-002 §6: this window is not the source of truth. It never edits domain
// objects directly — every change goes out as an application command and
// comes back as a refreshed read-only projection.

#pragma once

#include <memory>
#include <optional>
#include <vector>

#include <QMainWindow>
#include <QString>

#include "erdflow/application/CommandStack.hpp"
#include "erdflow/domain/Project.hpp"
#include "erdflow/domain/identity/IdGenerator.hpp"

class QAction;
class QLabel;
class QStackedWidget;
class QTabBar;
class QTreeWidget;
class QTreeWidgetItem;

namespace erdflow::desktop {

/// The five representations of one project (PRODUCT §1.1). Only Conceptual
/// has a real editor so far; the rest are honest placeholders rather than
/// stubs pretending to work.
enum class Stage { Conceptual = 0, Schema, Table, Sql, Data };

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onCreateEntity();
    void onRenameEntity();
    void onDeleteEntity();
    void onAddAttribute();
    void onCreateRelationship();
    void onUndo();
    void onRedo();
    void onStageChanged(int index);
    void onExplorerSelectionChanged();

private:
    void buildMenus();
    void buildToolBar();
    void buildDockPanels();
    void buildWorkspace();
    void buildStatusBar();

    /// Rebuilds every read-only view from the domain model. Called after each
    /// command; a later phase replaces this with targeted change
    /// notifications once the model is large enough to need them.
    void refreshFromModel();
    void refreshExplorer();
    void refreshProperties();
    void refreshActionStates();

    /// Runs a command through the stack and reports failure in the status bar
    /// rather than silently swallowing it.
    void run(std::unique_ptr<application::Command> command, const QString& failureContext);

    /// Entity currently selected in the explorer, when exactly one is.
    [[nodiscard]] std::optional<domain::EntityId> selectedEntityId() const;

    /// Every entity currently selected, in explorer order. Creating a
    /// relationship needs two of them.
    [[nodiscard]] std::vector<domain::EntityId> selectedEntityIds() const;

    // --- Model ------------------------------------------------------------
    domain::UuidV7IdGenerator idGenerator_;
    domain::Project project_;
    application::CommandStack commands_;

    // --- Widgets ----------------------------------------------------------
    QTreeWidget* explorer_{nullptr};
    QTreeWidget* properties_{nullptr};
    QStackedWidget* workspace_{nullptr};
    QTabBar* stageBar_{nullptr};
    QLabel* zoomLabel_{nullptr};
    QLabel* messageLabel_{nullptr};

    QAction* createEntityAction_{nullptr};
    QAction* renameEntityAction_{nullptr};
    QAction* deleteEntityAction_{nullptr};
    QAction* addAttributeAction_{nullptr};
    QAction* createRelationshipAction_{nullptr};
    QAction* undoAction_{nullptr};
    QAction* redoAction_{nullptr};
};

} // namespace erdflow::desktop
