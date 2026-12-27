DELETE FROM lesson
 WHERE lesson_id = ?
   AND is_builtin = FALSE
   AND EXISTS (SELECT 1 FROM app_user WHERE user_id = ? AND role = 'teacher')