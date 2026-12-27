SELECT lesson_id, title, content_md, is_builtin
FROM lesson ORDER BY is_builtin DESC,
    CASE lesson_key WHEN 'algebra' THEN 1 WHEN 'modular-arithmetic' THEN 2
                    WHEN 'primes-euler' THEN 3 WHEN 'euclid-inverse' THEN 4
                    WHEN 'cpp-examples' THEN 5 ELSE 100 END,
    title COLLATE "C" ASC, lesson_id ASC