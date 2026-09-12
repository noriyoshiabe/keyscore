#pragma once

#include <QObject>
#include "core/Controller.h"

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
