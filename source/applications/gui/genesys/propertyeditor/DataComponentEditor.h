#ifndef DATACOMPONENTEDITOR_H
#define DATACOMPONENTEDITOR_H

#include <functional>
#include <iostream>

#include <QObject>
#include <QWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QPushButton>
#include <QInputDialog>

#include "kernel/simulator/PropertyGenesys.h"
#include "kernel/util/List.h"

class DataComponentProperty;
class ComboBoxEnum;

class DataComponentEditor : public QObject {
public:
    using AfterChange = std::function<void()>;

    DataComponentEditor(
        GenesysKernel::PropertyEditorGenesys* editor,
        GenesysKernel::SimulationControl* property,
        AfterChange afterChange = {}
        );

    DataComponentEditor(
        GenesysKernel::PropertyEditorGenesys* editor,
        GenesysKernel::List<GenesysKernel::SimulationControl*>* properties,
        AfterChange afterChange = {}
        );

    ~DataComponentEditor() override = default;

public:
    void open_window(GenesysKernel::SimulationControl* property);
    void open_window(GenesysKernel::List<GenesysKernel::SimulationControl*>* properties);

    void configure_properties(GenesysKernel::SimulationControl* property);
    void configure_properties(GenesysKernel::List<GenesysKernel::SimulationControl*>* properties);

private:
    void _notifyChanged();

    void editProperty(GenesysKernel::SimulationControl* property);
    void editProperty(GenesysKernel::List<GenesysKernel::SimulationControl*>* properties);

private:
    QWidget* _window = nullptr;
    QTreeWidget* _view = nullptr;
    QPushButton* _edit = nullptr;
    QInputDialog* _newValue = nullptr;

    GenesysKernel::PropertyEditorGenesys* _editor = nullptr;
    AfterChange _afterChange;
};

#endif // DATACOMPONENTEDITOR_H
