INSERT INTO assessment_variant (test_id, variant_number, questions)
VALUES (?, ?, CAST(? AS jsonb))
