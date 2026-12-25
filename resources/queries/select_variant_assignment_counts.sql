SELECT v.variant_id, v.variant_number, COUNT(a.assignment_id)
FROM assessment_variant v LEFT JOIN test_assignment a
    ON a.test_id = v.test_id AND a.variant_id = v.variant_id
WHERE v.test_id = ? GROUP BY v.variant_id, v.variant_number
ORDER BY v.variant_number
