// ERDFlow — Application
//
// ADR-006: application-level semantic commands are the authoritative mutation
// mechanism. Nothing here inherits from QUndoCommand or knows Qt exists; the
// desktop layer adapts these to QUndoStack, never the other way round.

#pragma once

#include <string>

#include "erdflow/domain/Project.hpp"
#include "erdflow/domain/Result.hpp"
#include "erdflow/domain/identity/IdGenerator.hpp"

namespace erdflow::application {

using domain::Result;
using domain::Unit;

/// Everything a command is allowed to touch. Passing this explicitly keeps
/// commands free of globals and makes them trivially testable against a
/// throwaway project and a seeded id generator.
struct CommandContext {
    domain::Project& project;
    domain::IdGenerator& idGenerator;
};

class Command {
public:
    virtual ~Command() = default;

    /// Short label for menus and history, e.g. "Rename Entity".
    [[nodiscard]] virtual std::string name() const = 0;

    /// Applies the change. Called once on first execution and again on every
    /// redo, so it must produce the same result each time — including
    /// reusing the identity minted on the first run (ADR-001 §20).
    virtual Result<Unit> execute(CommandContext& context) = 0;

    /// Reverses the change so that the model, and every stable id in it,
    /// returns to its previous state.
    virtual Result<Unit> undo(CommandContext& context) = 0;

    /// Collapses a rapid sequence of like edits into one history entry —
    /// typing in a rename box should not produce one undo step per keystroke.
    /// Returns false by default; the stack then keeps both commands.
    virtual bool mergeWith(const Command& /*next*/) { return false; }
};

} // namespace erdflow::application
