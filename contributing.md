# Contributing to Sinter Font
[![GitHub](https://img.shields.io/badge/Platform-GitHub-green)](https://github.com/is-nobody/sinter-font)
[![Sinter Font](https://img.shields.io/badge/Sinter-Font-blue)](https://github.com/is-nobody/sinter-font)

Thank you for your interest in contributing to the Sinter Font builder! This guide will help you understand our development process and how to submit changes effectively. Whether you're fixing a typo or changing a glyph, your contribution matters.

Please note that by participating in this project, you agree to abide by our [Code of Conduct](code_of_conduct.md). We expect all contributors to help us maintain a welcoming and respectful community.

## Table of Contents
- [License](#license)
- [Development Setup](#development-setup)
- [Understanding the Project](#understanding-the-project)
- [Finding a Task](#finding-a-task)
- [Code Style Rules](#code-style-rules)
- [Using AI Agents](#using-ai-agents)
- [Making Changes](#making-changes)
- [Testing Your Changes](#testing-your-changes)
- [Submitting Changes](#submitting-changes)
- [Review Process](#review-process)
- [Getting Help](#getting-help)
- [What Makes a Good Contribution](#what-makes-a-good-contribution)

## License
By contributing to Sinter Font, you agree that your contributions will be licensed under the [MIT License](license). You still own your code. However, you allow the project to use, modify, and distribute it forever, anywhere in the world, without excluding anyone else from using it too.

## Development Setup
### Prerequisites
- **C99 compiler** - GCC, Clang or MSVC
- **CMake** (3.13 or newer) - For building the project
- **Git** - For version control

### Set Up Your Workspace
1. Fork the repository on GitHub
2. Clone your fork locally:

```bash
git clone https://github.com/YOUR-USERNAME/sinter-font.git
cd sinter-font
```

3. Add the original repository as upstream (to keep your fork updated):

```bash
git remote add upstream https://github.com/is-nobody/sinter-font
```

4. Create a new branch for your work:

```bash
git checkout -b feature/your-feature-name
```

Branch naming examples:
- `feature/add-latin-extended-b`
- `fix/ring-seam-join`
- `docs/update-pipeline-section`

## Understanding the Project
### Project Structure
| Location                                    | Description                                       |
|---------------------------------------------|---------------------------------------------------|
| [`sinter_font.c`](sinter_font.c)                | Public C API implementation and builder          |
| [`sinter_font.h`](sinter_font.h)            | Public C API header                               |
| [`source/`](source/)                        | Source code                                       |
| [`source/common`](source/common/)           | Shared buffer helpers                             |
| [`source/geometry`](source/geometry/)       | Shapes, primitives, regions, curve fitting        |
| [`source/poly`](source/poly/)               | Polygon union, boolean ops, morphology, simplify  |
| [`source/glyph`](source/glyph/)             | Glyph definitions and composites                  |
| [`source/table`](source/table/)             | Character tables (Latin-1, Ext-A, Cyrillic, ...)  |
| [`source/layout`](source/layout/)           | GPOS kerning and GSUB ccmp tables                 |
| [`source/ttf`](source/ttf/)                 | TrueType writer                                   |
| [`resources/`](resources/)                  | Logo and the built font                           |

## Finding a Task
Before making changes, check these places:

- **Issues** - Look for issues
- **Discussions** - Ask questions or suggest ideas
- **Glyphs** - Check `source/glyph/` for the current character set

## Code Style Rules
### C Code Style
Follow the existing style throughout the codebase.

Rules to follow:

1. **Indentation:** Use 4 spaces (no tabs)
2. **Function names:** Use `snake_case` (e.g., `glyph_stroke`)
3. **Variable names:** Use `snake_case` (e.g., `ring_count`)
4. **Operators:** Add spaces around them (`a + b`, not `a+b`)
5. **Parentheses:** No space after function name (`greet(name)`, not `greet (name)`)
6. **Comments:** Explain *why*, not only *what*
7. **Standard:** C99 only. No compiler extensions, no POSIX calls

### Naming Conventions
- **Types:** `PascalCase` (`Glyph`, `Outline`, `Rings`)
- **Functions and variables:** `snake_case` (`poly_union`, `glyph_soft_rings`)
- **Public API prefix:** `sinter_font_` (`sinter_font_build`)
- **Module prefix:** the name of the module's source file (`poly_`, `glyph_`, `ttf_`)

### Commit Messages
Write clear, descriptive commit messages. Each commit message must include a type prefix:

| Type       | Description                  | Example                                          |
|------------|------------------------------|--------------------------------------------------|
| `feature`  | New feature or functionality | `feature: Latin Extended-B glyphs`               |
| `fix`      | Bug fix                      | `fix: ring seam loses its join`                  |
| `docs`     | Documentation updates        | `docs: describe the softening pipeline`          |
| `refactor` | Code restructuring           | `refactor: move poly helpers into one module`    |

Format:

```
<type>: <description in present tense>
```

Keep commits focused: one logical change per commit with its type prefix.

## Using AI Agents
### Project Policy
Sinter permits the use of AI tools to accelerate development, but with restrictions.

### Usage Rules
1. **Code Review**: You bear full responsibility for the quality and correctness of AI-generated code
2. **Understanding**: You must understand and be able to explain every fragment of code you submit
3. **Testing**: AI-generated code must pass the same testing as manually written code

Remember: you are the author of the code, and AI is merely a tool.

## Making Changes
### Step-by-Step Process
1. Update your fork before starting:

```bash
git checkout main
git pull upstream main
git push origin main
git checkout -b feature/your-feature
```

2. Make focused changes - One feature or fix per branch
3. Test your changes as you go (see Testing section)
4. Update documentation if you change the output or the build
5. Commit your changes with a clear message

### Code Navigation Tips
- Start with `sinter_font.c` to see how the font is assembled
- Read the pipeline section of the [readme](readme.md) before changing outline code
- Look at a similar glyph in `source/glyph/` before adding a new one
- Use `fprintf(stderr, ...)` for debugging (remove before committing)

## Testing Your Changes
### Building
```bash
cmake -S . -B build/ -DCMAKE_BUILD_TYPE=Debug
cmake --build build/ --parallel
```

### Manual Testing
Sinter Font does not ship an automated test suite yet, so verify your
changes by:

- Building the font and opening it in a text viewer or a browser
- Rendering the changed characters and checking the glyph shapes by eye
- Running under ASan or valgrind to catch memory errors
- Watching for new compiler warnings — the build is expected to be `-Wall -Wextra -pedantic` clean

### Adding Tests
When a test suite lands, new features must include tests and bug fixes
must include regression tests.

## Submitting Changes
### 1. Save Your Changes
```bash
git add .
git commit -m "fix: description of your change"
git push origin feature/your-feature-name
```

### 2. Create a Pull Request
Go to your fork on GitHub and click **"Compare & pull request"**

Fill in the PR template completely:

```markdown
## Description
What does this PR do?

## Type of Change
- [ ] Bug fix
- [ ] New feature
- [ ] Documentation update
- [ ] Refactor

## Testing
How did you test this?

## Related Issues
Closes #(issue number)
```

## Review Process
Maintainers will review your code:

- They may suggest changes — this is normal and helpful!
- Address feedback by updating your branch
- Push additional commits to the same branch

Once approved, your changes will be merged

### Review Timeline
- First review within 3-5 days
- Minor changes: faster
- Large features: may take longer

## Getting Help
### Before Asking
1. Read the [readme](readme.md)
2. Search existing issues and discussions
3. Look at similar code in the project
4. Check `source/glyph/` for existing glyph definitions

### When You Need Help
1. **Ask in Discussions** - For general questions
2. **Comment on Issues** - For specific problems
3. **Tag maintainers** - If directed in the issue

### Communication Tips
- Be clear about what you're trying to do
- Share what you've already tried
- Include error messages or screenshots
- Be patient and respectful

## What Makes a Good Contribution
### Small Contributions
- Fix typos in documentation
- Improve error messages
- Add helpful comments
- Update outdated information

### Bigger Contributions
- Fix glyph shapes
- Add new character sets
- Improve the outline pipeline
- Add an automated test suite

### Thank You!
Your contributions make Sinter Font better for everyone.

Remember:
- Everyone starts somewhere
- Questions are always welcome
- Your perspective is valuable
- You're making a difference

Happy coding!
