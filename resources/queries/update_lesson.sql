UPDATE lesson
   SET title = ?, content_md = ?, updated_at = CURRENT_TIMESTAMP
 WHERE lesson_id = ?
   AND EXISTS (SELECT 1 FROM app_user WHERE user_id = ? AND role = 'teacher')