#pragma once

class RootGeometry;
class StaffGeometry;

class Renderer {
public:
    virtual ~Renderer() = default;

    virtual void visit(RootGeometry &root) = 0;
    virtual void visit(StaffGeometry &staff) = 0;
};
