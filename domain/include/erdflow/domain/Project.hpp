// ERDFlow — Domain
//
// DOMAIN_MODEL §3. The top-level semantic container.
//
// RelationalSchema, PhysicalModel, CrossLevelMappings and GenerationBaselines
// are deliberately absent: ROADMAP Rule 2 says build the smallest useful
// slice, and ADR-001 §58 says implement identity categories only when their
// models arrive. They are added in ERA 4, not reserved as empty fields now.

#pragma once

#include <string>

#include "erdflow/domain/conceptual/ConceptualModel.hpp"
#include "erdflow/domain/identity/Ids.hpp"

namespace erdflow::domain {

struct ProjectMetadata {
    std::string name{"Untitled"};
    std::string description;
    std::string author;

    /// Format version of the .erdx envelope this project was loaded from or
    /// will be written to. Owned here so the Domain can reason about
    /// compatibility without knowing how files are read (ADR-005).
    int formatVersion{1};
};

class Project {
public:
    Project(ProjectId id, ProjectMetadata metadata)
        : id_(id), metadata_(std::move(metadata)) {}

    [[nodiscard]] const ProjectId& id() const { return id_; }

    [[nodiscard]] const ProjectMetadata& metadata() const { return metadata_; }
    [[nodiscard]] ProjectMetadata& metadata() { return metadata_; }

    [[nodiscard]] const conceptual::ConceptualModel& conceptualModel() const {
        return conceptualModel_;
    }
    [[nodiscard]] conceptual::ConceptualModel& conceptualModel() { return conceptualModel_; }

private:
    ProjectId id_;
    ProjectMetadata metadata_;
    conceptual::ConceptualModel conceptualModel_;
};

} // namespace erdflow::domain
