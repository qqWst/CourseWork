SELECT a.assignment_id, a.variant_id, v.variant_number
FROM test_assignment a JOIN assessment_variant v
    ON v.test_id = a.test_id AND v.variant_id = a.variant_id
WHERE a.test_id = ? AND a.student_id = ? FOR UPDATE OF a
