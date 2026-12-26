---
name: review-python
description: Review Python and Django code, templates and plain JavaScript included, for correctness, data and security bugs. Use when asked to review, audit or check a change in a Python or Django project.
allowed-tools: Read, Grep, Glob, Bash
---

# Review Python and Django

Read the change first, then the code around it. Report findings, do not edit.

Look for, in this order:

1. **Data.** A model change without its migration, a migration that loses or cannot convert existing
   rows, several writes that must succeed together outside `transaction.atomic`, a read followed by
   a write that a second request can slip between, a rule kept in a view that the model or a
   database constraint should hold.
2. **Security.** A view that changes data on `GET`, `csrf_exempt`, `mark_safe` or `|safe` on user
   text, `innerHTML` built from user text, SQL put together from strings, input used without a form
   or other validation.
3. **Correctness.** A missing object that gives 500 instead of 404, a mutable default argument, an
   `except` that hides the error, naive datetimes, a queryset evaluated at import time.
4. **Queries.** A query inside a loop or a template loop where `select_related`, `prefetch_related`
   or an annotation does it once, `len()` or a truth test that loads rows only to count them.
5. **Django already has it.** Hand-written code for what forms, generic views, model choices,
   `get_object_or_404` or `{% url %}` do.
6. **JavaScript.** A failed request that leaves the page showing something the server did not save,
   a missing CSRF token, a listener attached more than once.

Report each finding as `file:line` plus one sentence. No praise, no summary of what the code does. If
nothing is wrong, say nothing is wrong.
