#pragma once

#include <PCH/PCH.h>
#include <Editor/Syntax/SyntaxHighlighter.h>
#include <Editor/TextEditor/TextEditor.h>

namespace Quoin
{
    // Remembers the highlighter state at the start of each line, so multi-line
    // constructs colour correctly while only visible lines are tokenized.
    // Use one cache per editor and highlighter.
    class HighlightCache
    {
    public:
        std::vector<Token> Highlight(TextEditor& Editor, const SyntaxHighlighter& Highlighter, std::size_t Line);

    private:
        // States[n] is the state before line n.
        std::vector<int> States{0};
    };
}
