INSERT INTO test_assignment (test_id, student_id, variant_id)
VALUES (?, ?, ?) ON CONFLICT (test_id, student_id) DO NOTHING
RETURNING assignment_id, variant_id
