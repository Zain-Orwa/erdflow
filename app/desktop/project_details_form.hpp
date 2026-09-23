// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#pragma once

#include "app/desktop/theme.hpp"

#include <QString>
#include <QWidget>

#include <functional>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace erdflow::desktop {

// What a project is called, where it goes, and what it is for.
//
// Asked on the home screen beside the route rather than in a dialog after it,
// so somebody can see what they chose while they name it, and change their
// mind about either without losing the other.
class ProjectDetailsForm final : public QWidget {
public:
    explicit ProjectDetailsForm(QWidget* parent = nullptr);

    void wear(ThemeId id);

    // Where a location comes from. Held as a question rather than answered
    // here, because answering it means opening the platform's own folder
    // chooser -- which stops and waits for somebody, and so cannot be part of
    // anything that has to run without one.
    std::function<QString(const QString& start)> ask_where;
    // Somebody asked for the project to be made, and everything needed is
    // filled in. A form that is not filled in never calls this.
    std::function<void()> create;
    std::function<void()> cancel;

    [[nodiscard]] QString project_name() const;
    [[nodiscard]] QString location() const;
    [[nodiscard]] QString description() const;
    [[nodiscard]] bool wants_own_folder() const;

    // Whether everything required has been given. A name and a location are
    // required; a description is not, and says so on its own label.
    [[nodiscard]] bool complete() const;
    // What is missing, in words, or nothing where nothing is.
    [[nodiscard]] QString what_is_missing() const;

private:
    void build();
    void follow_the_form();

    ThemeId theme_ = ThemeId::Azure;
    QLineEdit* name_ = nullptr;
    QLineEdit* where_ = nullptr;
    QPlainTextEdit* about_ = nullptr;
    QCheckBox* own_folder_ = nullptr;
    QPushButton* browse_ = nullptr;
    QPushButton* create_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QLabel* trouble_ = nullptr;
};

} // namespace erdflow::desktop
