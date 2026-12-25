INSERT INTO app_user (username, password_salt, password_hash, password_iterations, role)
VALUES (?, ?, ?, ?, ?) RETURNING user_id
