// ERDFlow — Application
//
// ADR-006. The history lives here so that undo/redo can be tested headlessly
// and reused by a future non-Qt front end.

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "erdflow/application/Command.hpp"

namespace erdflow::application {

class CommandStack {
public:
    explicit CommandStack(CommandContext context) : context_(context) {}

    /// Runs the command and, only if it succeeded, pushes it onto the
    /// history. A failed command must leave neither the model nor the
    /// history changed.
    Result<Unit> execute(std::unique_ptr<Command> command);

    Result<Unit> undo();
    Result<Unit> redo();

    [[nodiscard]] bool canUndo() const { return cursor_ > 0; }
    [[nodiscard]] bool canRedo() const { return cursor_ < commands_.size(); }

    /// Label of the command undo/redo would act on, or empty if none.
    [[nodiscard]] std::string undoText() const;
    [[nodiscard]] std::string redoText() const;

    [[nodiscard]] std::size_t depth() const { return commands_.size(); }
    [[nodiscard]] std::size_t cursor() const { return cursor_; }

    /// True when the model matches the last saved point.
    [[nodiscard]] bool isClean() const { return cursor_ == cleanCursor_; }
    void markClean() { cleanCursor_ = cursor_; }

    void clear();

    [[nodiscard]] CommandContext& context() { return context_; }

private:
    CommandContext context_;
    std::vector<std::unique_ptr<Command>> commands_;

    /// Number of commands currently applied. Everything at or after the
    /// cursor is redoable.
    std::size_t cursor_{0};
    std::size_t cleanCursor_{0};
};

} // namespace erdflow::application
