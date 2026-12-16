#ifndef ENTITIES_ENTITY_VISITOR_H_
#define ENTITIES_ENTITY_VISITOR_H_

class Robot;
class Player;
class Factory;

class EntityVisitor {
public:
	virtual ~EntityVisitor() = default;

	virtual void Visit(Robot&) = 0;
	virtual void Visit(Player&) = 0;
	virtual void Visit(Factory&) = 0;
};

#endif