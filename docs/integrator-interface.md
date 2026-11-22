# Integrators: how EMMA moves time forward

This document explains what an integrator is and why a simulation needs one, and the problems that shaped how EMMA's two integrators fit together. The C++, including inheritance and virtual functions explained from the beginning, is in `personal/integrator-interface-code.md`. The two integrators themselves are explained in `energy-drift.md`, which compares how accurate they are, and `ias15.md`, which explains how IAS15 works.

## 1. Integrators: what they are and why we need them

### Moving forward in small steps

Newton's laws give each body's acceleration from the forces on it at one moment. They don't directly say where the bodies will be a day later, because the forces change as the bodies move. So a simulation goes forward in small steps: use the acceleration to change each body's velocity a little, use the velocity to change its position a little, work out the new forces, and repeat. This is integration, and the method that does it is an integrator.

Every simulation of moving bodies needs one. Without it you'd only know the forces at the start, never where anything goes.

### Speed or accuracy

Shorter steps follow the real motion more closely but take more work. Different integrators make that trade-off differently: some take one cheap guess per step, others work much harder per step to be far more accurate.

### EMMA's two integrators

Velocity Verlet is fast. It works out the forces once per piece of a step, and its energy error wobbles around a fixed value instead of growing, so it's good for long runs and many bodies.

IAS15 is accurate. It works out the forces 15 to 25 times per piece and keeps its errors near the rounding limit of a double. That's worth it for a few bodies, close encounters, and checking results, such as relativity's turn of S2's orbit (`relativity.md`).

## 2. Problems and decisions

### Two integrators, one simulation

Problem: the rest of the simulation shouldn't care which integrator is running. If it did, every place that touches the integrator would need an "if Verlet, do this, else if IAS15, do that", and adding a third method would mean finding and changing all of them.

Decision: I split the work into three roles.

- `Integrator` is a job description: whoever takes the job must be able to step the world forward, be told when the bodies change, and give its name.
- `VerletIntegrator` and `IAS15Integrator` are two workers who take that job.
- `Simulation` hires someone who fits the job description. It doesn't know or care which one it has.

That makes three things possible: the sidebar can swap integrators at any moment, the tests can run the same scenarios through both, and a third integrator would need no change to `Simulation` at all.

### Swapping while the simulation runs

Problem: the Physics tab can switch integrators at any moment, and a new integrator knows nothing about the bodies it's given.

Decision: every swap goes through one function, `setIntegrator`, which hands the new integrator over and tells it the bodies are new to it.

### Many bodies

Problem: above 64 bodies, EMMA gets the forces from a Barnes-Hut tree, which approximates far-away groups of bodies. The approximation shifts a little each time the tree is rebuilt, and IAS15 reads those small jumps as fast-changing motion and makes its pieces very short.

Decision: each integrator says whether it needs exact forces. IAS15 says yes, and above 64 bodies `Simulation` switches it to Verlet by itself. The sidebar says so.

### Collisions and trails inside a step

Problem: both integrators split a step into smaller pieces when they need to, through a close pass for example. Collisions have to be checked and trail points recorded after every piece, or a fast body could skip through another between two pieces. But collisions and trails aren't the integrator's job.

Decision: `Simulation` passes the integrator a small function, `afterPiece`, and the integrator runs it after every piece.

### Bodies that disappear in the middle of a step

Problem: each integrator keeps some data per body, stored by the body's place in the list. A merge removes a body and shifts every body after it, so that data no longer belongs to the right bodies.

Decision: after a merge, `Simulation` calls the integrator's `forgetHistory`, and the integrator throws that data away.

### The path preview

Problem: the dashed preview of a new body's path runs every frame while you hover, 60 times a second, so it has to be cheap. The real Verlet looks at every pair of bodies, Earth and Moon included, so in the solar system its pieces are never longer than about 0.13 day. Hovering out near Neptune, the preview looks one Neptune orbit ahead, about 165 years: with the real integrator that's hundreds of thousands of pieces per frame.

Decision: `Simulation::predictPath` keeps its own small copy of Verlet. Its step rule only looks at how close the new body is to each of the heaviest bodies, and ignores the Moon circling Earth, which the preview doesn't need. That's at most 8,000 pieces per frame. It uses the same forces as the bodies feel, relativity included, so the preview shows the path the body will really take. Same method, different job.

## Glossary

| Term | Meaning |
|---|---|
| Integrator | The method that moves bodies forward in time |
