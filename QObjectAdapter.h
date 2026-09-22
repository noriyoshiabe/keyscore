#pragma once

#include "core/Controller.h"

#include <QObject>
#include <memory>

class QObjectAdapter : public QObject, public Controller::Observer {
    Q_OBJECT

public:
    std::shared_ptr<Controller> controller;

    void update(Controller &controller) override {
        emit modelUpdated();
    }

signals:
    void modelUpdated();
};
