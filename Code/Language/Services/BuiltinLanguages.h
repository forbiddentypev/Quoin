#pragma once

#include <PCH/PCH.h>
#include <Language/API/LanguageSupport.h>

namespace Quoin
{
    std::shared_ptr<LanguageSupport> CreatePlainLanguage();
    // Lexical colouring, a heuristic outline and bracket checking. No compiler
    // is involved.
    std::shared_ptr<LanguageSupport> CreateCppLanguage();
    std::shared_ptr<LanguageSupport> CreateCMakeLanguage();
}
