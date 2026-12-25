SELECT a.test_id, t.is_builtin, v.questions
FROM test_assignment a
JOIN assessment_test t ON t.test_id = a.test_id
JOIN assessment_variant v ON v.test_id = a.test_id AND v.variant_id = a.variant_id
WHERE a.assignment_id = ? AND a.test_id = ? AND a.student_id = ?
FOR UPDATE OF a
