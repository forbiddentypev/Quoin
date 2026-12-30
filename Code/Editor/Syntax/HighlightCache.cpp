#include <PCH/PCH.h>
#include <Editor/Syntax/HighlightCache.h>

namespace Quoin
{
    std::vector<Token> HighlightCache::Highlight(TextEditor& Editor, const SyntaxHighlighter& Highlighter,
                                                 std::size_t Line)
    {
        const std::size_t Dirty = Editor.TakeDirtyLine();
        if (Dirty != std::string::npos && Dirty + 1 < States.size())
        {
            States.resize(Dirty + 1);
        }
        const TextBuffer& Buffer = Editor.GetBuffer();
        if (Line >= Buffer.GetLineCount())
        {
            return {};
        }
        while (States.size() <= Line)
        {
            int State = States.back();
            Highlighter.Highlight(Buffer.GetLine(States.size() - 1), State);
            States.push_back(State);
        }
        int State = States[Line];
        return Highlighter.Highlight(Buffer.GetLine(Line), State);
    }
}
