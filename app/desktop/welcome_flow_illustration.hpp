// ERDFlow — settled work. Do not change, replace or re-style anything here to
// suit something new you have been asked to build. If what you are building
// genuinely contradicts what is here, stop and ask Zain, who owns this project:
// say what you want to change, what the application will LOOK like afterwards,
// and whether it is a gain or a loss. He decides. Fixing a real defect is not
// covered by this — fix it and say what was wrong. Full rule: CLAUDE.md.
#pragma once

#include "app/desktop/theme.hpp"

#include <QColor>
#include <QPointF>
#include <QString>
#include <QTimer>
#include <QWidget>

#include <cstddef>
#include <vector>

namespace erdflow::desktop {

// The mark drawn on a card that circles the database.
enum class HeroIcon { Conceptual, Relational, Sql, None };

// One of the cards. Everything about it is given rather than built in, so the
// same drawing serves the home screen, a marketing page and anything else that
// wants it: the component is not a picture of this screen, it is a component.
struct HeroOrbitItem {
    QString id;
    HeroIcon icon = HeroIcon::None;
    QString title;
    QString subtitle;          // optional; drawn under the title where given
    QColor accent;
    bool visible = true;
    // Where the card sits in the loop, from nothing to one, and how far it
    // drifts once there is motion. Carried now though nothing moves yet, so
    // that giving it motion is giving these numbers to a clock rather than
    // rebuilding the drawing around them.
    double orbit_phase = 0.0;
    double orbit_radius_x = 4.0;
    double orbit_radius_y = 3.0;
};

// The ERDFlow illustration: a database with the three stages of the work
// circling it.
//
// Drawn rather than loaded. A picture of the interface would be a picture of
// one moment of one version of it -- wrong the first time a colour changes,
// and unusable at any other size. Every part of this is vector, in the theme's
// own tokens, at whatever size it is given.
//
// Qt Widgets throughout. The specification allows a contained QML island as a
// last resort; it is not needed, and ERDFlow's shell stays what it is.
class WelcomeFlowIllustration final : public QWidget {
public:
    explicit WelcomeFlowIllustration(QWidget* parent = nullptr);

    void wear(ThemeId id);

    // What the cards say. Passing none puts back the three the product uses.
    void show_items(std::vector<HeroOrbitItem> items);
    [[nodiscard]] const std::vector<HeroOrbitItem>& items() const { return items_; }

    // The three ready-made sets. The first is what the home screen shows; the
    // others exist to prove the component is not built for one caller, and to
    // be there when a second caller wants them.
    [[nodiscard]] static std::vector<HeroOrbitItem> product_cards(const Tokens& t);
    [[nodiscard]] static std::vector<HeroOrbitItem> marketing_cards(const Tokens& t);

    // Whether the drawing moves.
    //
    // Motion is a courtesy, never a carrier of meaning: everything the
    // illustration says, it says standing still. So it can always be stopped,
    // and stopping it loses nothing.
    void set_moving(bool on);
    [[nodiscard]] bool moving() const { return moving_; }
    // What the machine asks for, where it can be asked. Honoured when the
    // illustration is first shown; an explicit `set_moving` afterwards wins,
    // because somebody who says so outranks a guess about them.
    [[nodiscard]] static bool platform_prefers_stillness();

    // Which card the pointer currently rests on, or none. For tests, which
    // cannot point a real mouse and read the answer off the drawing.
    [[nodiscard]] int hovered_card() const { return under_pointer_; }
    // How far a card has turned around its loop, from nothing to one. For
    // tests, which cannot wait through a real twelve seconds and then read
    // the answer back off the drawing either.
    [[nodiscard]] double turn_of(std::size_t which) const {
        return which < turns_.size() ? turns_[which] : 0.0;
    }

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    // The clock runs only while the drawing is on screen. A home screen behind
    // a workspace must not be repainting twenty times a second for nobody.
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    // Each layer of the drawing, in the order the specification names them.
    void draw_glow(QPainter& painter, const QRectF& stage) const;
    void draw_base(QPainter& painter, const QRectF& stage) const;
    void draw_database(QPainter& painter, const QRectF& stage) const;
    void draw_connectors(QPainter& painter, const QRectF& stage) const;
    void draw_card(QPainter& painter, const HeroOrbitItem& item, const QRectF& where) const;
    void draw_icon(QPainter& painter, const HeroOrbitItem& item, const QRectF& into) const;

    // Where each card sits at this moment, and where it rests. Kept apart so
    // that stopping the motion is a matter of not asking for the drift, never
    // of putting anything back.
    [[nodiscard]] QPointF drift_of(std::size_t which, double scale) const;
    [[nodiscard]] QRectF stage_of() const;

    ThemeId theme_ = ThemeId::Azure;
    std::vector<HeroOrbitItem> items_;
    bool moving_ = true;
    bool asked_the_platform_ = false;
    // Where the loop has got to, from nothing to one. One for the whole
    // drawing, which the connectors and the database follow, and one for each
    // card, which lets a single card be held still under the pointer while the
    // rest carry on -- and lets it take up again from where it stopped rather
    // than jumping to where it would have been.
    double turned_ = 0.0;
    std::vector<double> turns_;
    QTimer* clock_ = nullptr;
    // Which card the pointer is resting on, which slows that one and leaves
    // the others alone.
    int under_pointer_ = -1;
};

} // namespace erdflow::desktop
