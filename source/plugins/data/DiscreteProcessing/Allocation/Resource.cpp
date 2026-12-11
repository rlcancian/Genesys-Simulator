/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Resource.cpp
 * Author: rafael.luiz.cancian
 *
 * Created on 21 de Agosto de 2018, 16:52
 */

#include "plugins/data/DiscreteProcessing/Allocation/Resource.h"
#include "../../../../kernel/simulator/essentialPlugins/Counter.h"
#include "../../../../kernel/simulator/model/Model.h"
#include "plugins/data/DiscreteProcessing/Schedule.h"

using namespace GenesysKernel;

using namespace Plugins;

#ifdef PLUGINCONNECT_DYNAMIC

extern "C" StaticGetPluginInformation GetPluginInformation() {
    return &Resource::GetPluginInformation;
}
#endif

ModelDataDefinition* Resource::NewInstance(Model* model, std::string name) {
    return new Resource(model, name);
}

std::string Resource::convertEnumToStr(ResourceState state) {
    switch (static_cast<int>(state)) {
    case 0: return "IDLE";
    case 1: return "BUSY";
    case 2: return "FAILED";
    case 3: return "INACTIVE";
    case 4: return "OTHER";
    }
    return "Unknown";
}

Resource::Resource(Model* model, std::string name) : ModelDataDefinition(model, Util::TypeOf<Resource>(), name) {
    _resourceEventHandlers->setSortFunc([](const SortedResourceEventHandler* a, const SortedResourceEventHandler* b) {
        return a->second < b->second; /// Handlers are sorted by priority
    });
    // OLD
    //GetterMemberDouble getter = DefineGetterMember<Resource>(this, &Resource::getCapacity);
    //SetterMemberDouble setter = DefineSetterMember<Resource>(this, &Resource::setCapacity);
    //model->getControls()->insert(new GenesysKernel::SimulationControl(Util::TypeOf<Resource>(), getName() + ".Capacity", getter, setter));
    //GetterMemberDouble getter2 = DefineGetterMember<Resource>(this, &Resource::getCostPerUse);
    //SetterMemberDouble setter2 = DefineSetterMember<Resource>(this, &Resource::setCostPerUse);
    //model->getControls()->insert(new GenesysKernel::SimulationControl(Util::TypeOf<Resource>(), getName() + ".CostPerUse", getter2, setter2));
    // ...
    //	PropertyT<unsigned int>* prop1 = new PropertyT<unsigned int>(Util::TypeOf<Resource>(), "Capacity",
    //			DefineGetter<Resource, unsigned int>(this, &Resource::getCapacity),
    //			DefineSetter<Resource, unsigned int>(this, &Resource::setCapacity));
    //	_parentModel->getControls()->insert(prop1);
    //	_addSimulationControl(prop1);

    SimulationControlGenericEnum<Resource::ResourceState, Resource>* propResourceState = new
        SimulationControlGenericEnum<Resource::ResourceState, Resource>(
            std::bind(&Resource::getResourceState, this),
            std::bind(&Resource::setResourceState, this, std::placeholders::_1),
            Util::TypeOf<Resource>(), getName(), "ResourceState", "");
    SimulationControlGeneric<unsigned int>* propCapacity = new SimulationControlGeneric<unsigned int>(
        std::bind(&Resource::getCapacity, this),
        std::bind(&Resource::setCapacity, this, std::placeholders::_1),
        Util::TypeOf<Resource>(), getName(), "Capacity", "");
    SimulationControlGeneric<double>* propCostBusyTimeUnit = new SimulationControlGeneric<double>(
        std::bind(&Resource::getCostBusyTimeUnit, this),
        std::bind(&Resource::setCostBusyTimeUnit, this, std::placeholders::_1),
        Util::TypeOf<Resource>(), getName(), "CostBusyTimeUnit", "");
    SimulationControlGeneric<double>* propCostIdleTimeUnit = new SimulationControlGeneric<double>(
        std::bind(&Resource::getCostIdleTimeUnit, this),
        std::bind(&Resource::setCostIdleTimeUnit, this, std::placeholders::_1),
        Util::TypeOf<Resource>(), getName(), "CostIdleTimeUnit", "");
    SimulationControlGeneric<double>* propCostPerUse = new SimulationControlGeneric<double>(
        std::bind(&Resource::getCostPerUse, this),
        std::bind(&Resource::setCostPerUse, this, std::placeholders::_1),
        Util::TypeOf<Resource>(), getName(), "CostPerUse", "");
    SimulationControlGenericClass<Schedule*, Model*, Schedule>* propCapacitySchedule = new SimulationControlGenericClass
        <Schedule*, Model*, Schedule>(
            _parentModel,
            std::bind(&Resource::getCapacitySchedule, this),
            std::bind(&Resource::setCapacitySchedule, this, std::placeholders::_1),
            Util::TypeOf<Resource>(), getName(), "CapacitySchedule", "");

    _parentModel->getControls()->insert(propResourceState);
    _parentModel->getControls()->insert(propCapacity);
    _parentModel->getControls()->insert(propCostBusyTimeUnit);
    _parentModel->getControls()->insert(propCostIdleTimeUnit);
    _parentModel->getControls()->insert(propCostPerUse);
    _parentModel->getControls()->insert(propCapacitySchedule);

    // setting property
    _addSimulationControl(propResourceState);
    _addSimulationControl(propCapacity);
    _addSimulationControl(propCostBusyTimeUnit);
    _addSimulationControl(propCostIdleTimeUnit);
    _addSimulationControl(propCostPerUse);
    _addSimulationControl(propCapacitySchedule);
}

Resource::~Resource() {
    if (_resourceEventHandlers != nullptr) {
        for (SortedResourceEventHandler* sreh : *_resourceEventHandlers->list()) {
            delete sreh;
        }
        _resourceEventHandlers->clear();
        delete _resourceEventHandlers;
        _resourceEventHandlers = nullptr;
    }

    if (_failures != nullptr) {
        for (Failure* failure : *_failures->list()) {
            if (failure != nullptr) {
                failure->falingResources()->remove(this);
            }
        }
        _failures->clear();
        delete _failures;
        _failures = nullptr;
    }
}

std::string Resource::show() {
    return ModelDataDefinition::show() +
        ",capacity=" + Util::StrTruncIfInt(std::to_string(_capacity)) +
        ",costBusyByTimeUnit=" + Util::StrTruncIfInt(std::to_string(_costBusyTimeUnit)) +
        ",costIdleByTimeUnit=" + Util::StrTruncIfInt(std::to_string(_costIdleTimeUnit)) +
        ",costPerUse=" + Util::StrTruncIfInt(std::to_string(_costPerUse)) +
        ",state=" + Util::StrTruncIfInt(std::to_string(static_cast<int>(_resourceState)));
}

bool Resource::seize(unsigned int quantity, double priority) {
    //@ TODO: Considere priority. (Is it here??)
    if (_reportStatistics) {
        _initStatisticsAndAccounting();
    }
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    _sumCapacityOverTime += _lastTimeCapacityEvaluated * getCapacity();
    _lastTimeCapacityEvaluated = tnow;
    int remainingCapacity = getCapacity() - _numberBusy;
    bool canSeize = remainingCapacity >= quantity;
    if (canSeize) {
        _sumNumberBusyOverTime += std::max<double>(_lastTimeReleased, _lastTimeSeized) * _lastTimeAnythingNumberBusy;
        _numberBusy += quantity;
        if (_reportStatistics) {
            _counterNumSeizes->incCountValue(quantity);
            _counterTotalCostPerUse->incCountValue(_costPerUse);
        }
        _lastTimeSeized = tnow; // instant when seized
        _lastTimeAnythingNumberBusy = _numberBusy;
        if (_resourceState != Resource::ResourceState::BUSY) {
            _resourceState = Resource::ResourceState::BUSY;
            if (_reportStatistics) {
                _counterTotalCostIdle->incCountValue(_costIdleTimeUnit * (tnow - _lastTimeIdle));
            }
            _lastTimeBusy = tnow;
        }
    }
    return canSeize;
}

void Resource::release(unsigned int quantity) {
    if (_reportStatistics) {
        _initStatisticsAndAccounting();
    }
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    _sumNumberBusyOverTime += std::max<double>(_lastTimeReleased, _lastTimeSeized) * _lastTimeAnythingNumberBusy;
    _sumCapacityOverTime += _lastTimeCapacityEvaluated * getCapacity();
    _lastTimeCapacityEvaluated = tnow;
    if (_numberBusy >= quantity) {
        _numberBusy -= quantity;
    }
    else {
        _numberBusy = 0;
    }
    if (_numberBusy == 0) {
        _resourceState = Resource::ResourceState::IDLE;
        if (_reportStatistics) {
            _counterTotalCostBusy->incCountValue(_costBusyTimeUnit * (tnow - _lastTimeBusy));
        }
        _lastTimeIdle = tnow;
    }
    _lastTimeReleased = tnow;
    _lastTimeAnythingNumberBusy = _numberBusy;
    double timeSeized = _lastTimeReleased - _lastTimeSeized;
    if (_reportStatistics) {
        _counterNumReleases->incCountValue(quantity);
        _cstatTimeSeized->getStatistics()->getCollector()->addValue(timeSeized);
        _counterTotalTimeSeized->incCountValue(timeSeized);
    }
    _notifyReleaseEventHandlers();
    _checkFailByCount();
}

void Resource::_fail() {
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    _sumCapacityOverTime += _lastTimeCapacityEvaluated * getCapacity();
    _originalCapacity = getCapacity();
    _lastTimeFailed = tnow;
    _lastTimeCapacityEvaluated = tnow;
    _capacity = 0;
    _isActive = false;
    _resourceState = ResourceState::FAILED;
    traceSimulation(
        this, "Resource \"" + getName() + "\" has failed. Capacity " + std::to_string(_originalCapacity) +
        " changed to 0");
}

void Resource::_active() {
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    _capacity = _originalCapacity;
    _lastTimeCapacityEvaluated = tnow;
    if (_reportStatistics) {
        _initStatisticsAndAccounting();
        double failureTime = tnow - _lastTimeFailed;
        _counterTotalTimeFailed->incCountValue(failureTime);
        _cstatTimeFailed->getStatistics()->getCollector()->addValue(failureTime);
    }
    _isActive = true;
    if (_numberBusy == 0)
        _resourceState = ResourceState::IDLE;
    else
        _resourceState = ResourceState::BUSY;
    traceSimulation(
        this, "Resource \"" + getName() + "\" has been activated. Capacity set back to " + std::to_string(_capacity));
}

//
//
//

void Resource::setResourceState(ResourceState _resourceState) {
    this->_resourceState = _resourceState;
}

Resource::ResourceState Resource::getResourceState() const {
    return _resourceState;
}

void Resource::setCapacity(unsigned int capacity) {
    _capacity = capacity;
}

unsigned int Resource::getCapacity() const {
    if (_capacitySchedule == nullptr || _parentModel == nullptr || !_isActive)
        return _capacity;
    else
        return _parentModel->parseExpression(_capacitySchedule->getExpression());
}

void Resource::setCostBusyTimeUnit(double _costBusyTimeUnit) {
    this->_costBusyTimeUnit = _costBusyTimeUnit;
}

double Resource::getCostBusyTimeUnit() const {
    return _costBusyTimeUnit;
}

void Resource::setCostIdleTimeUnit(double _costIdleTimeUnit) {
    this->_costIdleTimeUnit = _costIdleTimeUnit;
}

double Resource::getCostIdleTimeUnit() const {
    return _costIdleTimeUnit;
}

void Resource::setCostPerUse(double _costPerUse) {
    this->_costPerUse = _costPerUse;
}

double Resource::getCostPerUse() const {
    return _costPerUse;
}

unsigned int Resource::getNumberBusy() const {
    return _numberBusy;
}

void Resource::addReleaseResourceEventHandler(ResourceEventHandler eventHandler, ModelComponent* component,
                                              unsigned int priority) {
    ModelComponent* compHandler;
    for (SortedResourceEventHandler* sreh : *_resourceEventHandlers->list()) {
        compHandler = sreh->first.second;
        if (compHandler == component) {
            return; // already exists. Do not insert again
        }
    }
    SortedResourceEventHandler* sortedEventHandler = new SortedResourceEventHandler({
        {eventHandler, component}, priority
    });
    _resourceEventHandlers->insert(sortedEventHandler);
}

double Resource::getLastTimeSeized() const {
    return _lastTimeSeized;
}

double Resource::getInstantCapacityUtilization() const {
    double capacity = getCapacity();
    if (capacity == 0)
        return 0.0;
    else
        return _numberBusy / capacity;
}

double Resource::getCapacityUtilization() const {
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    if (_parentModel != nullptr && tnow > 0)
        return _sumNumberBusyOverTime / (_sumCapacityOverTime * tnow);
    else
        return 0.0;
}

double Resource::getSeizedUtilization() const {
    double tnow = _parentModel->getSimulation()->getSimulatedTime();
    if (_parentModel != nullptr && tnow > 0 && _counterTotalTimeSeized != nullptr)
        return _counterTotalTimeSeized->getCountValue() / tnow;
    else
        return 0.0;
}

void Resource::insertFailure(Failure* failure) {
    _failures->insert(failure);
    failure->falingResources()->insert(this);
}

void Resource::removeFailure(Failure* failure) {
    _failures->remove(failure);
    failure->falingResources()->remove(this);
}

void Resource::setCapacitySchedule(Schedule* _capacitySchedule) {
    this->_capacitySchedule = _capacitySchedule;
}

Schedule* Resource::getCapacitySchedule() const {
    return _capacitySchedule;
}


//
//
//

void Resource::_checkFailByCount() {
    for (Failure* failure : *_failures->list()) {
        if (failure->getFailureType() == Failure::FailureType::COUNT) {
            failure->checkIsGoingToFailByCount(this);
        }
    }
}

//

void Resource::_initBetweenReplications() {
    ModelDataDefinition::_initBetweenReplications();
    _lastTimeSeized = 0.0;
    _lastTimeReleased = 0.0;
    _lastTimeFailed = 0.0;
    _lastTimeCapacityEvaluated = 0.0;
    _lastTimeAnythingNumberBusy = 0.0;
    _lastTimeIdle = 0.0;
    _lastTimeBusy = 0.0;
    _sumNumberBusyOverTime = 0.0;
    _sumCapacityOverTime = 0.0;
    _numberBusy = 0;
    _isActive = true;
}

void Resource::_notifyReleaseEventHandlers() {
    for (SortedResourceEventHandler* sortedHandler : *_resourceEventHandlers->list()) {
        ResourceEventHandler handler = sortedHandler->first.first;
        handler(this);
    }
}

bool Resource::_loadInstance(PersistenceRecord* fields) {
    bool res = ModelDataDefinition::_loadInstance(fields);
    if (res) {
        _capacity = fields->loadField("capacity", DEFAULT.capacity);
        _costBusyTimeUnit = fields->loadField("costBusyTimeUnit", DEFAULT.cost);
        _costIdleTimeUnit = fields->loadField("costIdleTimeUnit", DEFAULT.cost);
        _costPerUse = fields->loadField("costPerUse", DEFAULT.cost);
        _resourceState = static_cast<Resource::ResourceState>(fields->loadField(
            "resourceState", static_cast<int>(DEFAULT.resourceState)));

        std::string scheduleName = fields->loadField("capacitySchedule", std::string(""));
        _capacitySchedule = static_cast<Schedule*>(_parentModel->getDataManager()->getDataDefinition(
            Util::TypeOf<Schedule>(), scheduleName));

        for (Failure* failure : *_failures->list()) {
            if (failure != nullptr) {
                failure->falingResources()->remove(this);
            }
        }
        _failures->clear();
        unsigned int failuresSize = fields->loadField("failures", 0u);
        for (unsigned int i = 0; i < failuresSize; i++) {
            std::string failureName = fields->loadField("failure" + Util::StrIndex(i), std::string(""));
            Failure* failure = static_cast<Failure*>(_parentModel->getDataManager()->getDataDefinition(
                Util::TypeOf<Failure>(), failureName));
            if (failure != nullptr) {
                insertFailure(failure);
            }
        }
    }
    return res;
}

void Resource::_saveInstance(PersistenceRecord* fields, bool saveDefaultValues) {
    ModelDataDefinition::_saveInstance(fields, saveDefaultValues);
    fields->saveField("capacity", _capacity, DEFAULT.capacity, saveDefaultValues);
    fields->saveField("costBusyTimeUnit", _costBusyTimeUnit, DEFAULT.cost, saveDefaultValues);
    fields->saveField("costIdleTimeUnit", _costIdleTimeUnit, DEFAULT.cost, saveDefaultValues);
    fields->saveField("costPerUse", _costPerUse, DEFAULT.cost, saveDefaultValues);
    fields->saveField("resourceState", static_cast<int>(_resourceState), static_cast<int>(DEFAULT.resourceState),
                      saveDefaultValues);
    fields->saveField("capacitySchedule", _capacitySchedule != nullptr ? _capacitySchedule->getName() : std::string(""),
                      std::string(""), saveDefaultValues);
    fields->saveField("failures", _failures->size(), 0u, saveDefaultValues);
    unsigned int i = 0;
    for (Failure* failure : *_failures->list()) {
        fields->saveField("failure" + Util::StrIndex(i), failure != nullptr ? failure->getName() : std::string(""),
                          std::string(""), saveDefaultValues);
        i++;
    }
}

bool Resource::_check(std::string& errorMessage) {
    /*!
     * \brief Validate resource basic semantic constraints.
     */
    bool resultAll = true;
    if (_capacity == 0) {
        errorMessage += "Resource capacity must be greater than zero. ";
        resultAll = false;
    }
    if (_costBusyTimeUnit < 0 || _costIdleTimeUnit < 0 || _costPerUse < 0) {
        errorMessage += "Resource costs must be non-negative. ";
        resultAll = false;
    }
    if (_capacitySchedule != nullptr) {
        bool scheduleOk = _parentModel->getDataManager()->check(Util::TypeOf<Schedule>(), _capacitySchedule,
                                                                getName() + ".CapacitySchedule", errorMessage);
        if (scheduleOk) {
            scheduleOk &= ModelDataDefinition::Check(_capacitySchedule, errorMessage);
        }
        resultAll &= scheduleOk;
    }
    for (Failure* failure : *_failures->list()) {
        resultAll &= _parentModel->getDataManager()->check(Util::TypeOf<Failure>(), failure, getName() + ".Failure",
                                                           errorMessage);
        if (failure != nullptr) {
            resultAll &= ModelDataDefinition::Check(failure, errorMessage);
        }
    }
    return resultAll;
}

void Resource::_onReplicationEnd(SimulationEvent* se) {
    if (!_reportStatistics || se == nullptr || _counterTotalTimeSeized == nullptr ||
        _cstatProportionSeized == nullptr || se->getSimulatedTime() <= 0.0) {
        return;
    }
    double totalTime = se->getSimulatedTime();
    double seizedTime = _counterTotalTimeSeized->getCountValue();
    double finalProportionSeized = seizedTime / totalTime;
    _cstatProportionSeized->getStatistics()->getCollector()->addValue(finalProportionSeized);
    // final proportionSeized is just one more value to this cstat
}

// void Resource::_createInternalAndAttachedData() {
//     if (_reportStatistics && _cstatTimeSeized == nullptr) {
//         _cstatProportionSeized = new StatisticsCollector(_parentModel, getName() + "." + "ProportionSeized", this);
//         _cstatCapacityUtilization = new
//             StatisticsCollector(_parentModel, getName() + "." + "CapacityUtilization", this);
//         _cstatTimeSeized = new StatisticsCollector(_parentModel, getName() + "." + "TimeSeized", this);
//         _cstatTimeFailed = new StatisticsCollector(_parentModel, getName() + "." + "TimeFailed", this);
//         _counterTotalTimeSeized = new Counter(_parentModel, getName() + "." + "TotalTimeSeized", this);
//         _counterTotalTimeFailed = new Counter(_parentModel, getName() + "." + "TotalTimeFailed", this);
//         _counterNumSeizes = new Counter(_parentModel, getName() + "." + "Seizes", this);
//         _counterNumReleases = new Counter(_parentModel, getName() + "." + "Releases", this);
//         _counterTotalCostBusy = new Counter(_parentModel, getName() + "." + "CostBusy", this);
//         _counterTotalCostIdle = new Counter(_parentModel, getName() + "." + "CostIdle", this);
//         _counterTotalCostPerUse = new Counter(_parentModel, getName() + "." + "CostPerUse", this);
//         _parentModel->getOnEventManager()->addOnReplicationEndHandler(this, &Resource::_onReplicationEnd);
//     }
//     if (_reportStatistics) {
//         if (_cstatProportionSeized != nullptr) _internalDataInsert("ProportionSeized", _cstatProportionSeized);
//         if (_cstatCapacityUtilization != nullptr) _internalDataInsert("CapacityUtilization", _cstatCapacityUtilization);
//         if (_cstatTimeSeized != nullptr) _internalDataInsert("TimeSeized", _cstatTimeSeized);
//         if (_cstatTimeFailed != nullptr) _internalDataInsert("TimeFailed", _cstatTimeFailed);
//         if (_counterTotalTimeSeized != nullptr) _internalDataInsert("TotalTimeSeized", _counterTotalTimeSeized);
//         if (_counterTotalTimeFailed != nullptr) _internalDataInsert("TotalTimeFailed", _counterTotalTimeFailed);
//         if (_counterNumSeizes != nullptr) _internalDataInsert("Seizes", _counterNumSeizes);
//         if (_counterNumReleases != nullptr) _internalDataInsert("Releases", _counterNumReleases);
//         if (_counterTotalCostBusy != nullptr) _internalDataInsert("CostBusy", _counterTotalCostBusy);
//         if (_counterTotalCostIdle != nullptr) _internalDataInsert("CostIdle", _counterTotalCostIdle);
//         if (_counterTotalCostPerUse != nullptr) _internalDataInsert("CostPerUse", _counterTotalCostPerUse);
//     }
//     else if (!_reportStatistics && _cstatTimeSeized != nullptr) {
//         _internalDataClear();
//         _cstatTimeSeized = nullptr;
//         _cstatTimeFailed = nullptr;
//         _cstatProportionSeized = nullptr;
//         _cstatCapacityUtilization = nullptr;
//         _counterTotalTimeSeized = nullptr;
//         _counterTotalTimeFailed = nullptr;
//         _counterNumSeizes = nullptr;
//         _counterNumReleases = nullptr;
//         _counterTotalCostPerUse = nullptr;
//         _counterTotalCostBusy = nullptr;
//         _counterTotalCostIdle = nullptr;
//     }
//
//     const std::string scheduleKey = getName() + ".CapacitySchedule";
//     if (_capacitySchedule != nullptr) {
//         _attachedDataInsert(scheduleKey, _capacitySchedule);
//     }
//     else {
//         _attachedDataRemove(scheduleKey);
//     }
//
//     std::map<std::string, ModelDataDefinition*>* attachedData = getAttachedData();
//     std::list<std::string> staleFailureKeys;
//     const std::string failurePrefix = getName() + ".Failure.";
//     for (const auto& pair : *attachedData) {
//         if (pair.first.rfind(failurePrefix, 0) == 0) {
//             staleFailureKeys.push_back(pair.first);
//         }
//     }
//     for (const std::string& key : staleFailureKeys) {
//         _attachedDataRemove(key);
//     }
//
//     for (Failure* failure : *_failures->list()) {
//         if (failure != nullptr) {
//             _attachedDataInsert(failurePrefix + failure->getName(), failure);
//         }
//     }
// }

//
//
//

GenesysKernel::PluginInformation* Resource::GetPluginInformation() {
    GenesysKernel::PluginInformation* info = new GenesysKernel::PluginInformation(Util::TypeOf<Resource>(), &Resource::LoadInstance,
                                                    &Resource::NewInstance);
    info->insertDynamicLibFileDependence("failure.so");
    info->insertDynamicLibFileDependence("schedule.so");
    //info->set...
    info->setCategory("Arena/Allocation");
    return info;
}

ModelDataDefinition* Resource::LoadInstance(Model* model, PersistenceRecord* fields) {
    Resource* newElement = new Resource(model);
    try {
        newElement->_loadInstance(fields);
    }
    catch (const std::exception& e) {
    }
    return newElement;
}

// void Resource::_createInternalStatisticReporters() { }

// void Resource::_createEditableDataDefinitions() { }

void Resource::_initStatisticsAndAccounting() {
    if (!_reportStatistics) {
        return;
    }
    if (_cstatProportionSeized == nullptr || _cstatCapacityUtilization == nullptr ||
        _cstatTimeSeized == nullptr || _cstatTimeFailed == nullptr ||
        _counterTotalTimeSeized == nullptr || _counterTotalTimeFailed == nullptr ||
        _counterNumSeizes == nullptr || _counterNumReleases == nullptr ||
        _counterTotalCostBusy == nullptr || _counterTotalCostIdle == nullptr ||
        _counterTotalCostPerUse == nullptr) {
        _createAttachedAttributes();
    }
}

void Resource::_createAttachedAttributes() {
    if (_reportStatistics) {
        if (_cstatProportionSeized == nullptr)
            _cstatProportionSeized = new StatisticsCollector(_parentModel, getName() + ".ProportionSeized", this);
        if (_cstatCapacityUtilization == nullptr)
            _cstatCapacityUtilization = new StatisticsCollector(_parentModel, getName() + ".CapacityUtilization", this);
        if (_cstatTimeSeized == nullptr)
            _cstatTimeSeized = new StatisticsCollector(_parentModel, getName() + ".TimeSeized", this);
        if (_cstatTimeFailed == nullptr)
            _cstatTimeFailed = new StatisticsCollector(_parentModel, getName() + ".TimeFailed", this);
        if (_counterTotalTimeSeized == nullptr)
            _counterTotalTimeSeized = new Counter(_parentModel, getName() + ".TotalTimeSeized", this);
        if (_counterTotalTimeFailed == nullptr)
            _counterTotalTimeFailed = new Counter(_parentModel, getName() + ".TotalTimeFailed", this);
        if (_counterNumSeizes == nullptr)
            _counterNumSeizes = new Counter(_parentModel, getName() + ".Seizes", this);
        if (_counterNumReleases == nullptr)
            _counterNumReleases = new Counter(_parentModel, getName() + ".Releases", this);
        if (_counterTotalCostBusy == nullptr)
            _counterTotalCostBusy = new Counter(_parentModel, getName() + ".CostBusy", this);
        if (_counterTotalCostIdle == nullptr)
            _counterTotalCostIdle = new Counter(_parentModel, getName() + ".CostIdle", this);
        if (_counterTotalCostPerUse == nullptr)
            _counterTotalCostPerUse = new Counter(_parentModel, getName() + ".CostPerUse", this);

        if (!_replicationEndHandlerRegistered) {
            _parentModel->getOnEventManager()->addOnReplicationEndHandler(this, &Resource::_onReplicationEnd);
            _replicationEndHandlerRegistered = true;
        }

        _mandatoryNonEditableDataDefinitionInsert("ProportionSeized", _cstatProportionSeized);
        _mandatoryNonEditableDataDefinitionInsert("CapacityUtilization", _cstatCapacityUtilization);
        _mandatoryNonEditableDataDefinitionInsert("TimeSeized", _cstatTimeSeized);
        _mandatoryNonEditableDataDefinitionInsert("TimeFailed", _cstatTimeFailed);
        _mandatoryNonEditableDataDefinitionInsert("TotalTimeSeized", _counterTotalTimeSeized);
        _mandatoryNonEditableDataDefinitionInsert("TotalTimeFailed", _counterTotalTimeFailed);
        _mandatoryNonEditableDataDefinitionInsert("Seizes", _counterNumSeizes);
        _mandatoryNonEditableDataDefinitionInsert("Releases", _counterNumReleases);
        _mandatoryNonEditableDataDefinitionInsert("CostBusy", _counterTotalCostBusy);
        _mandatoryNonEditableDataDefinitionInsert("CostIdle", _counterTotalCostIdle);
        _mandatoryNonEditableDataDefinitionInsert("CostPerUse", _counterTotalCostPerUse);
    }
    else if (_cstatProportionSeized != nullptr || _cstatCapacityUtilization != nullptr ||
             _cstatTimeSeized != nullptr || _cstatTimeFailed != nullptr ||
             _counterTotalTimeSeized != nullptr || _counterTotalTimeFailed != nullptr ||
             _counterNumSeizes != nullptr || _counterNumReleases != nullptr ||
             _counterTotalCostBusy != nullptr || _counterTotalCostIdle != nullptr ||
             _counterTotalCostPerUse != nullptr) {
        _mandatoryNonEditableDataDefinitionsClear();
        _cstatTimeSeized = nullptr;
        _cstatTimeFailed = nullptr;
        _cstatProportionSeized = nullptr;
        _cstatCapacityUtilization = nullptr;
        _counterTotalTimeSeized = nullptr;
        _counterTotalTimeFailed = nullptr;
        _counterNumSeizes = nullptr;
        _counterNumReleases = nullptr;
        _counterTotalCostPerUse = nullptr;
        _counterTotalCostBusy = nullptr;
        _counterTotalCostIdle = nullptr;
    }

    const std::string scheduleKey = getName() + ".CapacitySchedule";
    if (_capacitySchedule != nullptr) {
        _optionalEditableDataDefinitionInsert(scheduleKey, _capacitySchedule);
    }
    else {
        _optionalEditableDataDefinitionRemove(scheduleKey);
    }

    std::map<std::string, ModelDataDefinition*>* attachedData = getAttachedData();
    std::list<std::string> staleFailureKeys;
    const std::string failurePrefix = getName() + ".Failure.";
    for (const auto& pair : *attachedData) {
        if (pair.first.rfind(failurePrefix, 0) == 0) {
            staleFailureKeys.push_back(pair.first);
        }
    }
    for (const std::string& key : staleFailureKeys) {
        _optionalEditableDataDefinitionRemove(key);
    }

    for (Failure* failure : *_failures->list()) {
        if (failure != nullptr) {
            _optionalEditableDataDefinitionInsert(failurePrefix + failure->getName(), failure);
        }
    }
}
