#!/bin/bash
set -e
cd "$(dirname "$0")"
mkdir -p resources/queries

cat > resources/queries/schema_check.sql <<'EOF'
SELECT to_regclass('public.app_user') IS NOT NULL
    AND to_regclass('public.lesson') IS NOT NULL
    AND to_regclass('public.assessment_test') IS NOT NULL
    AND to_regclass('public.assessment_variant') IS NOT NULL
    AND to_regclass('public.test_assignment') IS NOT NULL
    AND to_regclass('public.assessment_attempt') IS NOT NULL
    AND to_regclass('public.assessment_answer') IS NOT NULL
    AND EXISTS (SELECT 1 FROM information_schema.columns
                WHERE table_schema = 'public'
                  AND table_name = 'app_user' AND column_name = 'role')
EOF

cat > resources/queries/insert_user.sql <<'EOF'
INSERT INTO app_user (username, password_salt, password_hash, password_iterations, role)
VALUES (?, ?, ?, ?, ?) RETURNING user_id
EOF

cat > resources/queries/exists_any_user.sql <<'EOF'
SELECT EXISTS (SELECT 1 FROM app_user)
EOF

cat > resources/queries/exists_teacher.sql <<'EOF'
SELECT EXISTS (SELECT 1 FROM app_user WHERE role = 'teacher')
EOF

cat > resources/queries/find_user_for_auth.sql <<'EOF'
SELECT user_id, username, password_salt, password_hash, password_iterations, role
FROM app_user WHERE username = ?
EOF

cat > resources/queries/insert_built_in_lesson.sql <<'EOF'
INSERT INTO lesson (lesson_key, title, content_md, is_builtin)
VALUES (?, ?, ?, TRUE) ON CONFLICT (lesson_key) DO NOTHING
EOF

cat > resources/queries/list_lessons.sql <<'EOF'
SELECT title, content_md
FROM lesson ORDER BY is_builtin DESC,
    CASE lesson_key WHEN 'algebra' THEN 1 WHEN 'modular-arithmetic' THEN 2
                    WHEN 'primes-euler' THEN 3 WHEN 'euclid-inverse' THEN 4
                    WHEN 'cpp-examples' THEN 5 ELSE 100 END,
    title COLLATE "C" ASC, lesson_id ASC
EOF

cat > resources/queries/insert_imported_lesson.sql <<'EOF'
INSERT INTO lesson (lesson_key, title, content_md, is_builtin, created_by)
SELECT ?, ?, ?, FALSE, user_id FROM app_user
WHERE user_id = ? AND role = 'teacher'
EOF

cat > resources/queries/insert_built_in_test.sql <<'EOF'
INSERT INTO assessment_test (title, created_at, is_builtin, builtin_key, is_published)
VALUES (?, CURRENT_TIMESTAMP, TRUE, ?, TRUE)
ON CONFLICT (builtin_key) DO NOTHING RETURNING test_id
EOF

cat > resources/queries/insert_teacher_test.sql <<'EOF'
INSERT INTO assessment_test (title, created_by, is_builtin, is_published)
VALUES (?, ?, FALSE, ?) RETURNING test_id
EOF

cat > resources/queries/insert_variant.sql <<'EOF'
INSERT INTO assessment_variant (test_id, variant_number, questions)
VALUES (?, ?, CAST(? AS jsonb))
EOF

cat > resources/queries/update_built_in_test_title.sql <<'EOF'
UPDATE assessment_test SET title = ? WHERE builtin_key = ?
EOF

cat > resources/queries/list_tests_for_teacher.sql <<'EOF'
SELECT t.test_id, t.title, t.created_at, t.is_builtin,
    (SELECT COUNT(*) FROM assessment_variant v WHERE v.test_id = t.test_id),
    (SELECT COUNT(*) FROM assessment_attempt r
     JOIN test_assignment a ON a.assignment_id = r.assignment_id
     WHERE a.test_id = t.test_id)
FROM assessment_test t
WHERE t.created_by = ? AND t.is_builtin = FALSE
ORDER BY t.created_at DESC, t.test_id DESC
EOF

cat > resources/queries/list_tests_for_student.sql <<'EOF'
SELECT t.test_id, t.title, t.created_at, t.is_builtin,
    (SELECT COUNT(*) FROM assessment_variant v WHERE v.test_id = t.test_id),
    (SELECT COUNT(*) FROM test_assignment a
     JOIN assessment_attempt r ON r.assignment_id = a.assignment_id
     WHERE a.test_id = t.test_id AND a.student_id = ?)
FROM assessment_test t
WHERE t.is_builtin = TRUE OR t.is_published = TRUE
ORDER BY t.created_at DESC, t.test_id DESC
EOF

cat > resources/queries/detailed_results_for_teacher.sql <<'EOF'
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
EOF

cat > resources/queries/detailed_results_for_student.sql <<'EOF'
SELECT r.attempt_id, t.title, u.username, r.attempt_number, r.score,
    r.question_count, r.submitted_at, v.variant_number, v.questions,
    aa.question_number, aa.submitted_answer, aa.is_correct
FROM assessment_attempt r
JOIN test_assignment a ON a.assignment_id = r.assignment_id
JOIN assessment_test t ON t.test_id = a.test_id
JOIN assessment_variant v ON v.test_id = a.test_id AND v.variant_id = a.variant_id
JOIN app_user u ON u.user_id = a.student_id
JOIN assessment_answer aa ON aa.attempt_id = r.attempt_id
WHERE a.student_id = ?
ORDER BY r.submitted_at DESC, t.title, r.attempt_number, aa.question_number
EOF

cat > resources/queries/select_assignment_for_update.sql <<'EOF'
SELECT a.assignment_id, a.variant_id, v.variant_number
FROM test_assignment a JOIN assessment_variant v
    ON v.test_id = a.test_id AND v.variant_id = a.variant_id
WHERE a.test_id = ? AND a.student_id = ? FOR UPDATE OF a
EOF

cat > resources/queries/select_test_for_start.sql <<'EOF'
SELECT title, is_builtin, is_published FROM assessment_test
WHERE test_id = ? FOR UPDATE
EOF

cat > resources/queries/select_variant_assignment_counts.sql <<'EOF'
SELECT v.variant_id, v.variant_number, COUNT(a.assignment_id)
FROM assessment_variant v LEFT JOIN test_assignment a
    ON a.test_id = v.test_id AND a.variant_id = v.variant_id
WHERE v.test_id = ? GROUP BY v.variant_id, v.variant_number
ORDER BY v.variant_number
EOF

cat > resources/queries/insert_assignment.sql <<'EOF'
INSERT INTO test_assignment (test_id, student_id, variant_id)
VALUES (?, ?, ?) ON CONFLICT (test_id, student_id) DO NOTHING
RETURNING assignment_id, variant_id
EOF

cat > resources/queries/select_attempt_count.sql <<'EOF'
SELECT COUNT(*) FROM assessment_attempt WHERE assignment_id = ?
EOF

cat > resources/queries/select_variant_questions.sql <<'EOF'
SELECT questions FROM assessment_variant WHERE test_id = ? AND variant_id = ?
EOF

cat > resources/queries/select_assignment_for_submit.sql <<'EOF'
SELECT a.test_id, t.is_builtin, v.questions
FROM test_assignment a
JOIN assessment_test t ON t.test_id = a.test_id
JOIN assessment_variant v ON v.test_id = a.test_id AND v.variant_id = a.variant_id
WHERE a.assignment_id = ? AND a.test_id = ? AND a.student_id = ?
FOR UPDATE OF a
EOF

cat > resources/queries/insert_attempt.sql <<'EOF'
INSERT INTO assessment_attempt (assignment_id, attempt_number, score, question_count)
VALUES (?, ?, ?, ?) RETURNING attempt_id, submitted_at
EOF

cat > resources/queries/insert_answer.sql <<'EOF'
INSERT INTO assessment_answer (attempt_id, question_number, submitted_answer, is_correct)
VALUES (?, ?, ?, ?)
EOF

cat > resources/queries/update_lesson.sql <<'EOF'
UPDATE lesson
   SET title = ?, content_md = ?, updated_at = CURRENT_TIMESTAMP
 WHERE lesson_id = ?
   AND EXISTS (SELECT 1 FROM app_user WHERE user_id = ? AND role = 'teacher')
EOF

echo "Готово. Создано файлов: $(ls resources/queries | wc -l)"