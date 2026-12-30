#include <PCH/PCH.h>
#include <Editor/Diagnostics/DiagnosticStore.h>

namespace Quoin
{
    void DiagnosticStore::Set(DocumentId Id, std::vector<Diagnostic> Diagnostics)
    {
        Entries[Id] = std::move(Diagnostics);
    }

    const std::vector<Diagnostic>& DiagnosticStore::Get(DocumentId Id) const noexcept
    {
        static const std::vector<Diagnostic> None;
        const auto Found = Entries.find(Id);
        return Found == Entries.end() ? None : Found->second;
    }

    const Diagnostic* DiagnosticStore::FindOnLine(DocumentId Id, std::size_t Line) const noexcept
    {
        const Diagnostic* Result = nullptr;
        for (const Diagnostic& Entry : Get(Id))
        {
            if (Entry.Range.Start.Line <= Line && Line <= Entry.Range.End.Line &&
                (!Result || Entry.Severity > Result->Severity))
            {
                Result = &Entry;
            }
        }
        return Result;
    }
}
