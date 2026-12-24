"""CPE Infinite 1.0 nightly. The native world streams active parts into Pymunk."""
import ctypes as ct
import math
import traceback

import pymunk as pm


class Body(ct.Structure):
    _fields_ = [(key, ct.c_double) for key in "x y angle vx vy spin w h mass".split()]
    _fields_ += [(key, ct.c_int) for key in "id kind sides launched held".split()]


class Link(ct.Structure):
    _fields_ = [(key, ct.c_int) for key in ("a", "b", "axle")]
    _fields_ += [("u", ct.c_float), ("v", ct.c_float)]


Step = ct.CFUNCTYPE(ct.c_int, ct.POINTER(Body), ct.c_int, ct.c_double, ct.c_double, ct.c_int, ct.c_int,
                    ct.POINTER(Link), ct.c_int, ct.POINTER(ct.c_double))
DECK, RAMP, SPRING, WHEEL = 3, 4, 5, 7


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
        self.joints = {}
        self.walls = []
        self.sector = None
        self.revision = revision

    def spring(self, arbiter, space, data):
        self.launches.add(arbiter.shapes[1].body)

    def boundaries(self, camera, infinite, terrain):
        sector = math.floor(camera / 32)
        if self.sector == sector:
            return
        if self.walls:
            self.space.remove(*self.walls)
        x = 32 * sector
        segments = [((x - 120, -.1), (x + 120, -.1))]
        if infinite:
            points = [(terrain[0] + 2 * i, terrain[i + 1] + .1) for i in range(97)]
            segments.extend(zip(points, points[1:]))
        else:
            segments.append(((-1, 15.6), (33, 15.6)))
            segments += [((x, -1), (x, 17)) for x in (-.1, 32.1)]
        self.walls = []
        for i, (a, b) in enumerate(segments):
            shape = pm.Segment(self.space.static_body, a, b, .1)
            if infinite and i:
                # Smooth contacts at internal edges so rolling wheels don't catch.
                shape.set_neighbors(points[max(0, i - 2)], points[min(96, i + 1)])
            shape.elasticity, shape.friction = .79, .82
            self.walls.append(shape)
        self.space.add(*self.walls)
        self.sector = sector

    def spawn(self, p):
        size = (p.w, p.h)
        radius = p.w / 2
        if p.held:
            body = pm.Body(body_type=pm.Body.STATIC)
            shape = pm.Circle(body, radius)
            shape.filter = pm.ShapeFilter(mask=0)
        elif p.kind in (DECK, RAMP, SPRING):
            body = pm.Body(body_type=pm.Body.STATIC)
            shape = pm.Poly.create_box(body, size)
        elif p.kind in (1, WHEEL) or p.sides == 0:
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
        shape.friction = 1.5 if p.kind == WHEEL else .72
        shape.elasticity = .08 if p.kind == WHEEL else .85 if p.kind == 1 else .29
        shape.collision_type = 1 if p.kind == SPRING else (2 if body.body_type == pm.Body.DYNAMIC else 0)
        self.space.add(body, shape)
        self.live[p.id] = (body, shape, p.held)

    def sync(self, parts, links, count):
        # Remove constraints before their bodies. Keep the solver's cached
        # impulses for unchanged connections, including across sector changes.
        removed = self.live.keys() - parts.keys()
        removed.update(k for k, p in parts.items() if k in self.live and self.live[k][2] != p.held)
        wanted = {}
        for i in range(count):
            link = links[i]
            wanted[link.a, link.b] = (link.axle, link.u, link.v)
        for pair, (spec, constraint) in list(self.joints.items()):
            if wanted.get(pair) != spec or not removed.isdisjoint(pair):
                self.space.remove(constraint)
                del self.joints[pair]
        for key in removed:
            body, shape, _ = self.live.pop(key)
            self.space.remove(shape, body)
        for key, part in parts.items():
            if key not in self.live:
                self.spawn(part)
        for pair, spec in wanted.items():
            if pair in self.joints:
                continue
            a, b = (self.live[k][0] for k in pair)
            if a.body_type == b.body_type == pm.Body.STATIC:
                continue
            axle, u, v = spec
            if axle:
                joint = pm.PivotJoint(a, b, (u, v), (0, 0))
                joint.collide_bodies = False
            else:
                joint = pm.SlideJoint(a, b, (0, 0), (0, 0), 0, u)
            joint.max_bias = 18
            self.space.add(joint)
            self.joints[pair] = (spec, joint)

    def advance(self, frame, count, gravity, camera, infinite, revision, links, link_count, terrain):
        try:
            if revision != self.revision:
                self.reset(revision)
            self.boundaries(camera, infinite, terrain)
            self.space.gravity = (0, gravity)
            parts = {frame[i].id: frame[i] for i in range(count)}
            self.sync(parts, links, link_count)
            moving = []
            for key, part in parts.items():
                body = self.live[key][0]
                if body.body_type == pm.Body.STATIC:
                    continue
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
