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
