#pragma once

#include <PCH/PCH.h>

#include <Core/Core.h>

#include <Editor/Documents/Document.h>

namespace Quoin
{
    struct DocumentEvent : Event
    {
        explicit DocumentEvent(DocumentId InId) : Id(InId) {}
        DocumentId Id;
    };

    struct DocumentOpenedEvent : DocumentEvent { using DocumentEvent::DocumentEvent; };
    struct DocumentChangedEvent : DocumentEvent { using DocumentEvent::DocumentEvent; };
    struct DocumentSavedEvent : DocumentEvent { using DocumentEvent::DocumentEvent; };
    struct DocumentClosedEvent : DocumentEvent { using DocumentEvent::DocumentEvent; };
}
