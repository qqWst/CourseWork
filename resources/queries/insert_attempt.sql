INSERT INTO assessment_attempt (assignment_id, attempt_number, score, question_count)
VALUES (?, ?, ?, ?) RETURNING attempt_id, submitted_at
