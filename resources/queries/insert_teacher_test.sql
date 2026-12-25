INSERT INTO assessment_test (title, created_by, is_builtin, is_published)
VALUES (?, ?, FALSE, ?) RETURNING test_id
