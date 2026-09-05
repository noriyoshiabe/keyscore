#pragma once

#include <QObject>
#include "Application.h"

class Representation : public QObject, public Observer {
    Q_OBJECT

public:
    std::shared_ptr<Application> application;

    void update() override;

signals:
    void modelUpdated();
};
