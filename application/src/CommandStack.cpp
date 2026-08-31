#include "erdflow/application/CommandStack.hpp"

#include "erdflow/domain/Result.hpp"

namespace erdflow::application {

Result<Unit> CommandStack::execute(std::unique_ptr<Command> command) {
    if (command == nullptr) {
        return domain::invalidArgument("null command");
    }

    auto result = command->execute(context_);
    if (!result) {
        // The command reported failure; history stays untouched.
        return result;
    }

    // A new edit discards any redo tail.
    commands_.resize(cursor_);
    if (cleanCursor_ > cursor_) {
        // The saved state now lives on a branch that can no longer be reached.
        cleanCursor_ = static_cast<std::size_t>(-1);
    }

    if (!commands_.empty() && commands_.back()->mergeWith(*command)) {
        // Merged into the previous entry; no new history step.
        return domain::success();
    }

    commands_.push_back(std::move(command));
    cursor_ = commands_.size();
    return domain::success();
}

Result<Unit> CommandStack::undo() {
    if (!canUndo()) {
        return domain::constraintViolated("nothing to undo");
    }

    auto result = commands_[cursor_ - 1]->undo(context_);
    if (!result) return result;

    --cursor_;
    return domain::success();
}

Result<Unit> CommandStack::redo() {
    if (!canRedo()) {
        return domain::constraintViolated("nothing to redo");
    }

    auto result = commands_[cursor_]->execute(context_);
    if (!result) return result;

    ++cursor_;
    return domain::success();
}

std::string CommandStack::undoText() const {
    return canUndo() ? commands_[cursor_ - 1]->name() : std::string{};
}

std::string CommandStack::redoText() const {
    return canRedo() ? commands_[cursor_]->name() : std::string{};
}

void CommandStack::clear() {
    commands_.clear();
    cursor_ = 0;
    cleanCursor_ = 0;
}

} // namespace erdflow::application
