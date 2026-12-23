"""CPE Infinite 1.0 nightly. The native world streams active parts into Pymunk."""
import ctypes as ct
import math
import traceback

import pymunk as pm


class Body(ct.Structure):
    _fields_ = [(key, ct.c_double) for key in "x y angle vx vy spin w h mass".split()]
    _fields_ += [(key, ct.c_int) for key in "id kind sides launched".split()]


Step = ct.CFUNCTYPE(ct.c_int, ct.POINTER(Body), ct.c_int, ct.c_double, ct.c_double, ct.c_int, ct.c_int)


class InfiniteCPE:
    def __init__(self):
        self.revision = None
        self.error = ""
        self.callback = Step(self.advance)

    def reset(self, revision):
        self.space = pm.Space()
        self.space.iterations = 16
        self.space.collision_slop = .008
        self.space.on_collision(1, 2, begin=self.spring)
        self.live = {}
        self.walls = []
        self.sector = None
        self.revision = revision

    def spring(self, arbiter, space, data):
        self.launches.add(arbiter.shapes[1].body)

    def boundaries(self, camera, infinite):
        sector = math.floor(camera / 32)
        if self.sector == sector:
            return
        if self.walls:
            self.space.remove(*self.walls)
        x = 32 * sector
        segments = [((x - 120, y), (x + 120, y)) for y in (-.1, 15.6)]
        if not infinite:
            segments += [((x, -1), (x, 17)) for x in (-.1, 32.1)]
        self.walls = []
        for a, b in segments:
            shape = pm.Segment(self.space.static_body, a, b, .1)
            shape.elasticity, shape.friction = .79, .82
            self.walls.append(shape)
        self.space.add(*self.walls)
        self.sector = sector

    def spawn(self, p):
        size = (p.w, p.h)
        radius = p.w / 2
        if p.kind >= 3:
            body = pm.Body(body_type=pm.Body.STATIC)
            shape = pm.Poly.create_box(body, size)
        elif p.kind == 1 or p.sides == 0:
            body = pm.Body(p.mass, pm.moment_for_circle(p.mass, 0, radius))
            shape = pm.Circle(body, radius)
        elif p.sides > 0:
            angles = (math.tau * n / p.sides for n in range(p.sides))
            vertices = [(radius * math.cos(a), radius * math.sin(a)) for a in angles]
            body = pm.Body(p.mass, pm.moment_for_poly(p.mass, vertices))
            shape = pm.Poly(body, vertices)
        else:
            body = pm.Body(p.mass, pm.moment_for_box(p.mass, size))
            shape = pm.Poly.create_box(body, size)
        body.position, body.angle = (p.x, p.y), p.angle
        shape.friction = .72
        shape.elasticity = .85 if p.kind == 1 else .29
        shape.collision_type = 1 if p.kind == 5 else (2 if p.kind < 3 else 0)
        self.space.add(body, shape)
        self.live[p.id] = (body, shape)

    def advance(self, frame, count, gravity, camera, infinite, revision):
        try:
            if revision != self.revision:
                self.reset(revision)
            self.boundaries(camera, infinite)
            self.space.gravity = (0, gravity)
            parts = {frame[i].id: frame[i] for i in range(count)}
            for key in self.live.keys() - parts.keys():
                body, shape = self.live.pop(key)
                self.space.remove(shape, body)
            moving = []
            for key, part in parts.items():
                if key not in self.live:
                    self.spawn(part)
                if part.kind >= 3:
                    continue
                body = self.live[key][0]
                body.position, body.angle = (part.x, part.y), part.angle
                body.velocity, body.angular_velocity = (part.vx, part.vy), part.spin
                moving.append((part, body))
            self.launches = set()
            self.space.step(1 / 120)
            for part, body in moving:
                part.x, part.y = body.position
                part.vx, part.vy = body.velocity
                part.angle, part.spin = body.angle, body.angular_velocity
                part.launched = body in self.launches
            return 1
        except Exception:
            self.error = traceback.format_exc()
            return 0
