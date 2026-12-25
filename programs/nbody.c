// Moves five bodies that attract each other, in single precision
#include "lib/io.h"

#define BODIES 5
#define STEPS 1000

typedef struct {
	float x, y, z, vx, vy, vz, mass;
} Body;

static Body bodies[BODIES] = {
	{0, 0, 0, 0, 0, 0, 40},
	{5, 0, 0.1f, 0, 2.8f, 0, 0.04f},
	{0, 9, 0.2f, -2.1f, 0, 0, 0.01f},
	{-13, 0, 0, 0, -1.75f, 0.1f, 0.002f},
	{0, -17, 0, 1.5f, 0, 0, 0.002f},
};

static void move(float time) {
	for (int i = 0; i < BODIES; i++) {
		Body *a = &bodies[i];
		for (int j = i + 1; j < BODIES; j++) {
			Body *b = &bodies[j];
			float dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;
			float square = dx * dx + dy * dy + dz * dz;
			float pull = time / (square * __builtin_sqrtf(square));
			a->vx -= dx * b->mass * pull;
			a->vy -= dy * b->mass * pull;
			a->vz -= dz * b->mass * pull;
			b->vx += dx * a->mass * pull;
			b->vy += dy * a->mass * pull;
			b->vz += dz * a->mass * pull;
		}
	}
	for (int i = 0; i < BODIES; i++) {
		Body *body = &bodies[i];
		body->x += time * body->vx;
		body->y += time * body->vy;
		body->z += time * body->vz;
	}
}

// Stays nearly the same if the simulation is accurate
static float energy(void) {
	float total = 0;
	for (int i = 0; i < BODIES; i++) {
		Body *a = &bodies[i];
		total += 0.5f * a->mass * (a->vx * a->vx + a->vy * a->vy + a->vz * a->vz);
		for (int j = i + 1; j < BODIES; j++) {
			Body *b = &bodies[j];
			float dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;
			total -= a->mass * b->mass / __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
		}
	}
	return total;
}

int main(void) {
	print("energy ");
	print_float(energy());
	for (int i = 0; i < STEPS; i++) move(0.01f);
	print(" became ");
	print_float(energy());
	print("\n");
	return 0;
}
