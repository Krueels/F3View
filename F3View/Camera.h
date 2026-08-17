class Camera
{
public:
	// ─── Valores atuais (usados para renderizar) ───
	glm::vec3 target = glm::vec3(0.0f);
	float yaw = 0.0f;
	float pitch = 0.4f;
	float distance = 5.0f;

	// ─── Valores desejados (alvo do movimento suave) ───
	glm::vec3 desiredTarget = glm::vec3(0.0f);
	float desiredYaw = 0.0f;
	float desiredPitch = 0.4f;
	float desiredDistance = 5.0f;

	static constexpr float minPitch = -1.4f;
	static constexpr float maxPitch = 1.4f;
	static constexpr float minDist = 1.0f;
	static constexpr float maxDist = 100.0f;
	static constexpr float smoothSpeed = 16.0f;

	// Interpola valores atuais em direção aos desejados
	void update(float dt) {
		float t = 1.0f - expf(-smoothSpeed * dt);
		target = glm::mix(target, desiredTarget, t);
		yaw = glm::mix(yaw, desiredYaw, t);
		pitch = glm::clamp(glm::mix(pitch, desiredPitch, t), minPitch, maxPitch);
		distance = glm::clamp(glm::mix(distance, desiredDistance, t), minDist, maxDist);
	}

	glm::vec3 getPosition() const
	{
		return target + glm::vec3(
			distance * cos(pitch) * sin(yaw),
			distance * sin(pitch),
			distance * cos(pitch) * cos(yaw)
		);
	}

	glm::mat4 getViewMatrix() const {
		return glm::lookAt(getPosition(), target, glm::vec3(0.0f, 1.0f, 0.0f));
	}

	void rotate(float deltaYaw, float deltaPitch) {
		desiredYaw -= deltaYaw;
		desiredPitch = glm::clamp(desiredPitch + deltaPitch, minPitch, maxPitch);
	}

	void zoom(float delta) {
		desiredDistance = glm::clamp(desiredDistance - delta, minDist, maxDist);
	}

	void pan(const glm::vec3& delta) {
		desiredTarget += delta;
	}

	void focus(const glm::vec3& newTarget, float) {
		desiredTarget = newTarget;
		desiredDistance = 12.0f;
	}
};