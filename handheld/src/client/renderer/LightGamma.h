#pragma once

// The Brightness option. Only drawing goes through it: mobs read the level's own light.
class LightGamma {
public:
	static void set(float value) { gamma() = value; }

	static float apply(float light) {
		const float dark = 1 - light;
		return light + gamma() * (1 - dark * dark * dark * dark - light);
	}

	static void apply(const float (&light)[16], float (&out)[16]) {
		for (int i = 0; i < 16; ++i)
			out[i] = apply(light[i]);
	}

private:
	static float& gamma() {
		static float value = 0;
		return value;
	}
};
