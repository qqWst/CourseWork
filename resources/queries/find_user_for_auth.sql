SELECT user_id, username, password_salt, password_hash, password_iterations, role
FROM app_user WHERE username = ?
