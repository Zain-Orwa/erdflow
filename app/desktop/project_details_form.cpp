// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#include "app/desktop/project_details_form.hpp"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace erdflow::desktop {
namespace {
constexpr int input_height = 42;
constexpr int description_height = 82;

QLabel* field_label(const QString& words, QWidget* parent) {
    auto* label = new QLabel(words, parent);
    label->setObjectName("projectFieldLabel");
    return label;
}
} // namespace

ProjectDetailsForm::ProjectDetailsForm(QWidget* parent) : QWidget(parent) {
    setObjectName("projectDetailsForm");
    build();
    wear(theme_);
}

void ProjectDetailsForm::build() {
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    auto* rule = new QFrame(this);
    rule->setObjectName("projectDetailsRule");
    rule->setFrameShape(QFrame::HLine);
    rule->setFixedHeight(1);
    column->addWidget(rule);
    column->addSpacing(26);

    auto* heading = new QLabel("Project details", this);
    heading->setObjectName("projectDetailsHeading");
    column->addWidget(heading);
    column->addSpacing(18);

    column->addWidget(field_label("Project name", this));
    column->addSpacing(6);
    name_ = new QLineEdit(this);
    name_->setObjectName("projectName");
    name_->setFixedHeight(input_height);
    name_->setPlaceholderText("University Management");
    column->addWidget(name_);
    column->addSpacing(18);

    column->addWidget(field_label("Location", this));
    column->addSpacing(6);
    auto* where_row = new QHBoxLayout;
    where_row->setSpacing(14);
    where_ = new QLineEdit(this);
    where_->setObjectName("projectLocation");
    where_->setFixedHeight(input_height);
    // Somewhere real to begin, so the commonest case needs no browsing at all.
    where_->setText(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                    + "/ERDFlow");
    where_row->addWidget(where_, 1);
    browse_ = new QPushButton("Browse...", this);
    browse_->setObjectName("projectBrowse");
    browse_->setFixedSize(122, input_height);
    where_row->addWidget(browse_);
    column->addLayout(where_row);
    column->addSpacing(18);

    column->addWidget(field_label("Description (optional)", this));
    column->addSpacing(6);
    about_ = new QPlainTextEdit(this);
    about_->setObjectName("projectDescription");
    about_->setFixedHeight(description_height);
    about_->setPlaceholderText(
        "E.g. University database with students, courses and professors...");
    column->addWidget(about_);
    column->addSpacing(18);

    own_folder_ = new QCheckBox("Create project folder", this);
    own_folder_->setObjectName("projectOwnFolder");
    own_folder_->setChecked(true);
    column->addWidget(own_folder_);
    column->addSpacing(16);

    // What is missing, said where it is missing from rather than in a box that
    // has to be dismissed before it can be put right.
    trouble_ = new QLabel(QString(), this);
    trouble_->setObjectName("projectTrouble");
    trouble_->setVisible(false);
    column->addWidget(trouble_);
    column->addSpacing(8);

    auto* actions = new QHBoxLayout;
    actions->setSpacing(14);
    actions->addStretch(1);
    create_ = new QPushButton("Create Project", this);
    create_->setObjectName("projectCreate");
    create_->setFixedSize(176, 44);
    create_->setDefault(true);
    actions->addWidget(create_);
    cancel_ = new QPushButton("Cancel", this);
    cancel_->setObjectName("projectCancel");
    cancel_->setFixedSize(116, 44);
    actions->addWidget(cancel_);
    column->addLayout(actions);

    connect(browse_, &QPushButton::clicked, this, [this] {
        if (!ask_where) return;
        const auto chosen = ask_where(where_->text());
        if (!chosen.isEmpty()) where_->setText(chosen);
    });
    connect(create_, &QPushButton::clicked, this, [this] {
        // Checked when it is pressed rather than by greying the button out. A
        // dead button says nothing about what is wrong with the form; this
        // says exactly which field is empty.
        if (!complete()) {
            trouble_->setText(what_is_missing());
            trouble_->setVisible(true);
            if (project_name().isEmpty()) name_->setFocus();
            else where_->setFocus();
            return;
        }
        trouble_->setVisible(false);
        if (create) create();
    });
    connect(cancel_, &QPushButton::clicked, this, [this] { if (cancel) cancel(); });
    connect(name_, &QLineEdit::textChanged, this, [this] { follow_the_form(); });
    connect(where_, &QLineEdit::textChanged, this, [this] { follow_the_form(); });
}

void ProjectDetailsForm::follow_the_form() {
    // A complaint goes as soon as what it was about is put right, rather than
    // sitting there contradicting the form.
    if (trouble_->isVisible() && complete()) trouble_->setVisible(false);
}

QString ProjectDetailsForm::project_name() const { return name_->text().trimmed(); }
QString ProjectDetailsForm::location() const { return where_->text().trimmed(); }
QString ProjectDetailsForm::description() const { return about_->toPlainText().trimmed(); }
bool ProjectDetailsForm::wants_own_folder() const { return own_folder_->isChecked(); }

bool ProjectDetailsForm::complete() const {
    return !project_name().isEmpty() && !location().isEmpty();
}

QString ProjectDetailsForm::what_is_missing() const {
    if (project_name().isEmpty() && location().isEmpty())
        return "A project needs a name and somewhere to live.";
    if (project_name().isEmpty()) return "Give the project a name.";
    if (location().isEmpty()) return "Say where the project should live.";
    return {};
}

void ProjectDetailsForm::wear(ThemeId id) {
    theme_ = id;
    const auto& t = tokens(id);
    // One sheet for the whole form, so every field is the same height, the
    // same radius and the same border without any of them being told twice.
    setStyleSheet(QStringLiteral(R"(
        QWidget#projectDetailsForm { background: transparent; }
        QFrame#projectDetailsRule { background: %1; border: none; }
        QLabel#projectDetailsHeading {
            color: %2; font-size: %3pt; font-weight: 700; background: transparent;
        }
        QLabel#projectFieldLabel {
            color: %2; font-size: 10.5pt; font-weight: 500; background: transparent;
        }
        QLabel#projectTrouble { color: %10; font-size: 10.5pt; background: transparent; }
        QLineEdit#projectName, QLineEdit#projectLocation, QPlainTextEdit#projectDescription {
            background: %4; border: 1px solid %5; border-radius: %6px;
            padding: 0 14px; font-size: 10.5pt; color: %2;
        }
        QPlainTextEdit#projectDescription { padding: 10px 14px; }
        QLineEdit#projectName:focus, QLineEdit#projectLocation:focus,
        QPlainTextEdit#projectDescription:focus { border: 2px solid %7; }
        QPushButton#projectBrowse, QPushButton#projectCancel {
            background: %4; border: 1px solid %5; border-radius: %8px;
            font-size: 10.5pt; font-weight: 600; color: %2;
        }
        QPushButton#projectBrowse:hover, QPushButton#projectCancel:hover { background: %9; }
        QPushButton#projectCreate {
            background: %7; border: none; border-radius: %8px;
            font-size: 10.5pt; font-weight: 600; color: #FFFFFF;
        }
        QPushButton#projectCreate:hover { background: %11; }
        QPushButton#projectCreate:pressed { background: %12; }
        QCheckBox#projectOwnFolder { color: %2; font-size: 10.5pt; background: transparent; }
    )").arg(t.border_soft.name(), t.text_primary.name())
       .arg(t.section_title.size * 0.75)
       .arg(t.surface.name(), t.border_medium.name())
       .arg(t.radius_input)
       .arg(t.primary.name())
       .arg(t.radius_button)
       .arg(t.hover_surface.name(), t.red.name(), t.primary_hover.name(),
            t.primary_pressed.name()));
}

} // namespace erdflow::desktop
