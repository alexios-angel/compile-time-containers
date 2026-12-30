# Instructions for AI assistants

- Run `./check` before you say that something works. CI runs the same script.
- Break new code on purpose, and see that a test notices.
- Change the README when what a user sees changes.
- Never change what is in `tests/cxx20/`. It shows that programs written for the first version
  still compile.

## Commits

- Hooks check each commit. When one is refused, read every line of the list, mend the message or
  the code, and commit again. Never use `--no-verify`.
- Write `area: do x` as the subject, at most 75 characters. Then say why the change is made, and
  after that what it does, wrapped at 72.
- Write for a reader who has this repository and nothing else. Name no step of a plan, no file that
  git does not track, and nothing that was said in a conversation.
- One logical change to a commit. Do not add a `Signed-off-by` line.
- End with `Co-Authored-By: <your model and version> <noreply@your-maker>`. Name the model, not the
  tool that runs it.
