INSERT INTO lesson (lesson_key, title, content_md, is_builtin, created_by)
SELECT ?, ?, ?, FALSE, user_id FROM app_user
WHERE user_id = ? AND role = 'teacher'
