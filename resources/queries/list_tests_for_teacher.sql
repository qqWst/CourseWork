SELECT t.test_id, t.title, t.created_at, t.is_builtin,
    (SELECT COUNT(*) FROM assessment_variant v WHERE v.test_id = t.test_id),
    (SELECT COUNT(*) FROM assessment_attempt r
     JOIN test_assignment a ON a.assignment_id = r.assignment_id
     WHERE a.test_id = t.test_id)
FROM assessment_test t
WHERE t.created_by = ? AND t.is_builtin = FALSE
ORDER BY t.created_at DESC, t.test_id DESC
