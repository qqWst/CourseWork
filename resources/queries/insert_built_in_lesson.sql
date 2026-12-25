INSERT INTO lesson (lesson_key, title, content_md, is_builtin)
VALUES (?, ?, ?, TRUE) ON CONFLICT (lesson_key) DO NOTHING
