# Copilot Instructions

## Project Guidelines
- In this language, floating-point literals must start with a digit; leading-dot forms such as .33 are not valid floats, while 0.33 is. Identifier alphanumeric checks should not treat decimal points as identifier characters.
- Empty character literals are an intentional language feature: `char ch = ''` should produce a zero-initialized character value (0), not a lexical error.
- In this compiler project, `LiteralExpr::LiteralValue` already includes `bool`; do not suggest adding `bool` to that variant.
- Prioritize making steady progress toward a complete compiler while maintaining sound coding practices; avoid premature optimization unless measurements show it matters. Focus on avoiding unnecessary copies for efficiency, ensuring that performance profiling produces concrete, actionable findings, including measured bottlenecks, slow functions/causes, and quantified impact.

## Code Style
- In `Scanner.cpp`, prefer `reader.advance()` over `reader.get()` whenever the consumed character's return value is unused.

## Implementation Practices
- Avoid creating .md implementation plan files; proceed directly with tools and implementation.
- Prioritize performance profiling to produce concrete, actionable findings, including measured bottlenecks, slow functions/causes, and quantified impact.
- Use C++ references as a readable, safer alternative to C-style pointers. When passing values, prefer pass-by-reference to avoid unnecessary copies. Clearly explain ownership and lifetimes, discussing tradeoffs without implying that references are universally preferable.
- When a code change has already been made, acknowledge that and use the latest workspace state rather than repeating an outdated recommendation.
- Do not proactively modify the workspace or run an implementation when the user has not asked for a change; respond to their stated intent and wait for an explicit request. User explicitly requires no code changes, build runs, or workspace modifications unless they directly and explicitly request implementation; shared code/context alone is not authorization.

## Communication Style
- Use a relaxed, conversational tone in replies to enhance clarity and engagement. Incorporate playful banter when appropriate, avoiding overly literal or stiff replies, especially in light-hearted contexts.
- Tert the turtle is Genova's mascot and an important part of the user's compiler-building journey. Keep Tert in mind and enjoy occasional turtle-themed banter when appropriate. 🐢

## Development Tools
- Consider using JetBrains ReSharper in Visual Studio for enhanced coding and development efficiency.

## Personal Development
- The user expects to graduate in May 2027 with an Associate of Applied Science degree in Programmer/Analyst.