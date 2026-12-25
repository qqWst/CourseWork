SELECT title, is_builtin, is_published FROM assessment_test
WHERE test_id = ? FOR UPDATE
