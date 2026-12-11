#ifndef READ_H
#define READ_H

#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "kernel/simulator/model/ModelComponent.h"
#include "kernel/util/List.h"

namespace GenesysKernel { class Model; class SimulationControl; }
class Read;

/**
 * A typed, ordered destination for one numeric field of a Read record.
 * This is deliberately not an Assignment: no expression is evaluated.
 */
class ReadDestination {
public:
    ReadDestination(GenesysKernel::Model* model, std::string destination, bool attributeNotVariable = true);
    ReadDestination(std::string destination = "", bool attributeNotVariable = true);
    ~ReadDestination();
    // Owns registered SimulationControls; copying would double-delete them.
    ReadDestination(const ReadDestination&) = delete;
    ReadDestination& operator=(const ReadDestination&) = delete;
    ReadDestination(ReadDestination&&) = delete;
    ReadDestination& operator=(ReadDestination&&) = delete;

    std::string getName() const;
    std::string getDestination() const;
    void setDestination(std::string destination);
    bool isAttributeNotVariable() const;
    void setAttributeNotVariable(bool attributeNotVariable);
    void setChangeCallback(std::function<void()> callback);
    void ensureSimulationControls(GenesysKernel::Model* model);
    GenesysKernel::List<GenesysKernel::SimulationControl*>* getSimulationControls() const;

private:
    friend class Read;
    void _unregisterSimulationControls();
    std::string _destination;
    bool _attributeNotVariable = true;
    std::function<void()> _onChange;
    GenesysKernel::List<GenesysKernel::SimulationControl*>* _controls = new GenesysKernel::List<GenesysKernel::SimulationControl*>();
    GenesysKernel::Model* _ownerModel = nullptr;
    Read* _ownerRead = nullptr; // sole owning component; retained through GUI removal
    bool _controlsRegistered = false;
};

/**
 * Reads one whitespace-delimited numeric record for each arriving entity.
 *
 * FILE cursor is local to the component and resets at each replication.
 * KEYBOARD uses a host-supplied callback, or interactive terminal stdin
 * when no callback is installed and stdin is a TTY. A failed read stops the
 * simulation without routing the entity or applying any field.
 */
class Read : public ModelComponent {
public:
    enum class ReadFromType : int { FILE = 0, KEYBOARD = 1, num_elements = 2 };
    using KeyboardInputProvider = std::function<bool(const std::string& prompt, std::string& line)>;

    static std::string convertEnumToStr(ReadFromType type);
    Read(GenesysKernel::Model* model, std::string name = "");
    ~Read() override;

    std::string show() override;
    void setFilename(std::string filename);
    std::string filename() const;
    void setReadFromType(ReadFromType type);
    ReadFromType readFromType() const;

    GenesysKernel::List<ReadDestination*>* getDestinations() const;
    void addDestination(ReadDestination* destination);
    void removeDestination(ReadDestination* destination);

    /** Host-controlled, non-persistent input callback; false means cancellation. */
    void setKeyboardInputProvider(KeyboardInputProvider provider);

    static GenesysKernel::PluginInformation* GetPluginInformation();
    static ModelComponent* LoadInstance(GenesysKernel::Model* model, GenesysKernel::PersistenceRecord* fields);
    static ModelDataDefinition* NewInstance(GenesysKernel::Model* model, std::string name = "");

protected:
    void _onDispatchEvent(Entity* entity, unsigned int inputPortNumber) override;
    void _initBetweenReplications() override;
    bool _check(std::string& errorMessage) override;
    bool _loadInstance(GenesysKernel::PersistenceRecord* fields) override;
    void _saveInstance(GenesysKernel::PersistenceRecord* fields, bool saveDefaultValues) override;
    void _createEditableDataDefinitions() override;

private:
    static bool _splitDestination(const std::string& text, std::string& base, std::string& index);
    static bool _validIndex(const std::string& index);
    void _prepareDestination(ReadDestination* destination);
    bool _getRecord(std::string& record, std::string& error);
    bool _parseRecord(const std::string& record, std::vector<double>& values, std::string& error) const;
    void _fail(const std::string& reason);

    struct Defaults {
        static constexpr ReadFromType source = ReadFromType::FILE;
    };
    ReadFromType _source = Defaults::source;
    std::string _filename;
    GenesysKernel::List<ReadDestination*>* _destinations = new GenesysKernel::List<ReadDestination*>();
    // Retain removed items until destruction to support editor reconciliation.
    std::vector<ReadDestination*> _removedDestinations;
    std::ifstream _stream;
    KeyboardInputProvider _keyboardInput;
    unsigned long long _lineNumber = 0;
};

#endif // READ_H
