// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#pragma once

#include "app/desktop/theme.hpp"

#include <QAbstractButton>
#include <QString>

#include <functional>
#include <vector>

namespace erdflow::desktop {

// The five ways a project can begin.
//
// Five routes above four levels is deliberate and not a miscount: Import
// Existing is an action rather than a level of the model, so it belongs in
// this list and nowhere in the other one.
enum class StartRoute { Conceptual, RelationalDesign, Sql, Template, Import };

// What a card says, and whether it may yet be taken.
//
// `Relational Design First` is here from the first day the screen exists and
// is deliberately not enabled: the route behind it needs relations made by
// hand, which ADR-021 calls Step B and which is not built. Showing where the
// product is going is worth doing; promising a route that cannot finish is
// not.
struct StartRouteDefinition {
    StartRoute route;
    const char* object_name;
    const char* title;
    const char* body;
    const char* helper;
    bool enabled;
    // Said on the card itself where a route cannot yet be taken, so nobody has
    // to hover to find out why it will not answer.
    const char* badge;
};

[[nodiscard]] const std::vector<StartRouteDefinition>& start_routes();

// One card. A real button rather than a painted rectangle, so it can be
// reached by tab, taken by space or return, and read out by whatever the
// platform reads interfaces with -- none of which a painted rectangle can do,
// and all of which the specification asks for.
class StartRouteCard final : public QAbstractButton {
public:
    StartRouteCard(const StartRouteDefinition& what, QWidget* parent);

    void wear(ThemeId id);
    [[nodiscard]] StartRoute route() const { return what_.route; }
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void paint_icon(QPainter& painter, const QRectF& into) const;

    StartRouteDefinition what_;
    ThemeId theme_ = ThemeId::Azure;
    bool under_pointer_ = false;
};

} // namespace erdflow::desktop
