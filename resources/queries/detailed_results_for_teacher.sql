SELECT r.attempt_id, t.title, u.username, r.attempt_number, r.score,
    r.question_count, r.submitted_at, v.variant_number, v.questions,
    aa.question_number, aa.submitted_answer, aa.is_correct
FROM assessment_attempt r
JOIN test_assignment a ON a.assignment_id = r.assignment_id
JOIN assessment_test t ON t.test_id = a.test_id
JOIN assessment_variant v ON v.test_id = a.test_id AND v.variant_id = a.variant_id
JOIN app_user u ON u.user_id = a.student_id
JOIN assessment_answer aa ON aa.attempt_id = r.attempt_id
WHERE t.created_by = ? AND t.is_builtin = FALSE
ORDER BY r.submitted_at DESC, t.title, u.username, r.attempt_number, aa.question_number
