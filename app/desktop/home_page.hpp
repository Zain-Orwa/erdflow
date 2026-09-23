// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#pragma once

#include "app/desktop/project_details_form.hpp"
#include "app/desktop/start_route_card.hpp"
#include "app/desktop/welcome_flow_illustration.hpp"
#include "app/desktop/theme.hpp"

#include <QWidget>

#include <functional>
#include <vector>

class QListWidget;
class QScrollArea;

namespace erdflow::desktop {

// The screen ERDFlow opens on.
//
// Three columns: what you can go to, what you can start, and what you can
// learn. It is a page of the application rather than a dialog, because a
// dialog is something you dismiss to get to the work and this is where the
// work is chosen.
//
// Built from its own parts in its own file. `main_window.cpp` is already five
// thousand lines, and a home screen folded into it would be a sixth thousand
// nobody could find their way around.
class HomePage final : public QWidget {
public:
    explicit HomePage(QWidget* parent = nullptr);

    // The palette it draws in. Everything here asks the resolved tokens rather
    // than a Theme's own fields, so a theme that states nothing still gets a
    // complete answer.
    void wear(ThemeId id);

    // Where the sidebar can send somebody. What each of these does belongs to
    // whoever owns the page, not to the page.
    std::function<void()> open_project;
    std::function<void()> new_project;
    std::function<void()> open_example;
    // Leave the home screen for the work, which is what pressing anything that
    // starts a project eventually does.
    std::function<void()> leave;
    // Where the platform's own folder chooser is opened, which the page does
    // not do itself: it stops and waits for somebody, and so cannot live in
    // anything that has to run without one.
    std::function<QString(const QString& start)> ask_where;

    // Choosing a card and starting a project are two different acts, and are
    // kept apart. Pressing a card only moves the choice; nothing is created
    // and nowhere is gone to until Create Project is pressed. A card that
    // started work the moment it was touched would make it impossible to look
    // at the five and decide.
    std::function<void(StartRoute)> route_selected;
    // Create Project was pressed, with the details filled in. A route that
    // cannot yet be taken is never chosen, so this is always one the
    // application can actually follow.
    std::function<void(StartRoute)> route_chosen;
    [[nodiscard]] StartRoute chosen_route() const { return chosen_; }

    // Which sidebar row is lit, by its position. For tests, which cannot read
    // pixels.
    [[nodiscard]] int chosen_row() const;
    [[nodiscard]] QStringList sidebar_labels() const;
    // The cards, in the order they are shown.
    [[nodiscard]] std::vector<StartRouteCard*> cards() const { return cards_; }
    [[nodiscard]] ProjectDetailsForm* details() const { return details_; }
    [[nodiscard]] WelcomeFlowIllustration* hero() const { return hero_; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void build_sidebar();
    void build_centre();
    void build_learning();
    void lay_out_cards();
    void lay_out();

    ThemeId theme_ = ThemeId::Azure;
    QListWidget* sidebar_ = nullptr;
    QWidget* centre_ = nullptr;
    QScrollArea* centre_scroll_ = nullptr;
    QWidget* learning_ = nullptr;
    QWidget* card_row_ = nullptr;
    ProjectDetailsForm* details_ = nullptr;
    WelcomeFlowIllustration* hero_ = nullptr;
    std::vector<StartRouteCard*> cards_;
    StartRoute chosen_ = StartRoute::Conceptual;
    // The room the centre was last given, which is what decides how many
    // cards fit on a line.
    int centre_room_ = 0;
};

} // namespace erdflow::desktop
