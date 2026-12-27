SELECT t.test_id, t.title, t.created_at, t.is_builtin,
    (SELECT COUNT(*) FROM assessment_variant v WHERE v.test_id = t.test_id),
    (SELECT COUNT(*) FROM test_assignment a
     JOIN assessment_attempt r ON r.assignment_id = a.assignment_id
     WHERE a.test_id = t.test_id AND a.student_id = ?),
    (SELECT r.score FROM test_assignment a
     JOIN assessment_attempt r ON r.assignment_id = a.assignment_id
     WHERE a.test_id = t.test_id AND a.student_id = ?
     ORDER BY r.submitted_at DESC, r.attempt_number DESC LIMIT 1),
    (SELECT r.question_count FROM test_assignment a
     JOIN assessment_attempt r ON r.assignment_id = a.assignment_id
     WHERE a.test_id = t.test_id AND a.student_id = ?
     ORDER BY r.submitted_at DESC, r.attempt_number DESC LIMIT 1)
FROM assessment_test t
WHERE t.is_builtin = TRUE OR t.is_published = TRUE
ORDER BY t.created_at DESC, t.test_id DESC