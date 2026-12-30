#pragma once

#include <PCH/PCH.h>
#include <Editor/Documents/Document.h>

namespace Quoin
{
    enum class DiagnosticSeverity
    {
        Information,
        Warning,
        Error
    };

    struct Diagnostic
    {
        DiagnosticSeverity Severity = DiagnosticSeverity::Information;
        TextRange Range;
        std::string Message;
    };

    // Diagnostics per document. Ranges are not adjusted when the text changes:
    // the producer publishes a fresh set.
    class DiagnosticStore
    {
    public:
        void Set(DocumentId Id, std::vector<Diagnostic> Diagnostics);
        void Clear(DocumentId Id) { Entries.erase(Id); }
        const std::vector<Diagnostic>& Get(DocumentId Id) const noexcept;
        // The most severe diagnostic touching a line, or null.
        const Diagnostic* FindOnLine(DocumentId Id, std::size_t Line) const noexcept;

    private:
        std::map<DocumentId, std::vector<Diagnostic>> Entries;
    };
}
