INSERT INTO assessment_test (title, created_at, is_builtin, builtin_key, is_published)
VALUES (?, CURRENT_TIMESTAMP, TRUE, ?, TRUE)
ON CONFLICT (builtin_key) DO NOTHING RETURNING test_id
