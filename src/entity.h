/*
 * entity.h - the one thing main() needs to know about anything that lives on the screen.
 *
 * The idea: every frame, main() walks through a list of entities, in a fixed order, and for each
 * one calls
 *       update(self)   advance this entity's own state by one frame (read keys, move, animate...)
 *       draw(self)     put the entity on screen the way its state says it should look now
 * main() knows nothing about what an entity is or what state it is in. Each entity keeps all of
 * that to itself, so each can be at a different point of a different animation, and they all
 * advance together every frame.
 *
 * To make a new kind of entity (see snowy.h / patrol.h for examples):
 *   1. Make a struct whose FIRST member is an Entity, followed by the entity's own state.
 *   2. Write its update() and draw() functions. They receive a pointer to the Entity part, which
 *      is also a pointer to the whole struct, so cast it back:  Snowy *s = (Snowy *)self;
 *   3. In its init function, store the two function pointers in the Entity part.
 *   4. Add it to the list in main.c.
 */
#ifndef ENTITY_H
#define ENTITY_H

typedef struct Entity {
    void (*update)(struct Entity *self);
    void (*draw)(struct Entity *self);
} Entity;

#endif
