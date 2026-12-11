#pragma once

#include <string>
#include <sstream>
#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <vector>
#include <stdexcept>
#include <type_traits>
#include "../util/Util.h"
#include "../util/List.h"

namespace GenesysKernel { class ModelDataDefinition; }
using GenesysKernel::ModelDataDefinition;

namespace GenesysKernel {

class SourceCodeString {
public:
    SourceCodeString() = default;
    SourceCodeString(const std::string& value) : _value(value) {}
    SourceCodeString(std::string&& value) : _value(std::move(value)) {}

    const std::string& str() const { return _value; }
    operator std::string() const { return _value; }

private:
    std::string _value;
};

inline std::ostream& operator<<(std::ostream& os, const SourceCodeString& value) {
    os << value.str();
    return os;
}


/**
 * @brief Base metadata for kernel-side control/response abstractions.
 *
 * Historically, the experiment layer in GenESyS evolved from the basic
 * ModelSimulation controls toward a more generic mechanism capable of exposing
 * arbitrary getters and setters from model-related classes.
 *
 * Despite the legacy name, this base currently lives in the simulation kernel
 * and supports kernel-side experiment/control abstractions rather than a
 * user-interface property editor.
 */
class PropertyGenesysBase {
public:
    PropertyGenesysBase(std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) {
		_className=className;
		_elementName=elementName;
		_propertyName=propertyName;
		_whatsThis=whatsThis;
		_isList=isList;
        _isClass=isClass;
        _isEnum=isEnum;
	}
	virtual ~PropertyGenesysBase() = default;
public:
	std::string whatsThis() const { return _whatsThis; }
	std::string getClassname() const { return _className; }
	std::string getElementName() const { return _elementName; }
	std::string getName() const { return _propertyName; }
	std::string propertyType() const { return _propertyType; }
    bool getIsList() const { return _isList; }
    bool getIsClass() const { return _isClass; }
    bool getIsEnum() const { return _isEnum; }
	void setWhatsThis(const std::string text);
	void setName(std::string name) { _propertyName = name; }
protected:
	std::string _elementName;
	std::string _className;
	std::string _propertyName;
	std::string _propertyType;
	std::string _whatsThis;
	bool _isList;
    bool _isClass;
    bool _isEnum;
};

class PropertyGenesys: public PropertyGenesysBase {
public:
	PropertyGenesys(std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", std::string propertyId="", std::string toolTip="", std::string statusTip="")
		: PropertyGenesysBase(className, elementName, propertyName, whatsThis){
		_propertyId=propertyId;
		_toolTip=toolTip;
		_statusTip=statusTip;
	}
	virtual ~PropertyGenesys() = default;
public:
	std::list<PropertyGenesys *> subProperties() const { return _subProperties; };
	std::string toolTip() const { return _toolTip; }
	std::string statusTip() const { return _statusTip; }
	std::string propertyName() const { return _propertyName; }
	std::string propertyId() const { return _propertyId; }
	bool isEnabled() const { return _isEnabled; }
	bool isModified() const { return _isModified; }
	bool isSubProperty()const { return _isSubProperty; }
	bool hasValue() const { return _hasValue; }
	std::string valueText() const { return "?"; } // @ToDo: (importante): implement value text
	void setToolTip(const std::string text);
	void setStatusTip(const std::string text);
	void setWhatsThis(const std::string text);
	void setPropertyName(const std::string text);
	void setPropertyId(const std::string text);
	void setEnabled(bool enable);
	void setModified(bool modified);
public:
	virtual bool compare(PropertyGenesys* otherProperty)const { return true; } // @ToDo: (importante): implement comparison
public:
	void addSubProperty(PropertyGenesys *property) {}
	void insertSubProperty(PropertyGenesys *property, PropertyGenesys *afterProperty) {}
	void removeSubProperty(PropertyGenesys *property) {}
protected:
	void propertyChanged() {}
protected:
	//friend class QtAbstractPropertyManager;
	std::string _className;
	std::string _propertyName;
	std::string _whatsThis;
	std::string _propertyId;
	std::string _toolTip;
	std::string _statusTip;
	std::list<PropertyGenesys*> _subProperties;
	bool _isEnabled;
	bool _isModified;
	bool _hasValue;
	bool _isSubProperty;
};

/**
 * @brief Read-only kernel-side simulation response abstraction.
 *
 * This is the intended kernel-level base for generic getter-based access to
 * observable model attributes, statistics and experiment responses.
 */
class SimulationResponse: public PropertyGenesysBase {
public:
    SimulationResponse(std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false)
        : PropertyGenesysBase(className, elementName, propertyName, whatsThis, isList, isClass, isEnum) {
    }
    virtual ~SimulationResponse() = default;
public:
	std::string show() const {
		std::string msg = "classname="+_className+ ", elementName="+_elementName+", name=\"" + _propertyName + "\"";
		msg += ", value="+getValue();
		return msg;
	}
	virtual std::string getValue() const = 0;
	virtual List<std::string>* getStrValues() { return nullptr; };
};

enum class SimulationControlEditorHint {
    Default,
    CodeEditor,
    MultiLineText,
    ParserExpression
};

/**
 * @brief Read/write kernel-side simulation control abstraction.
 *
 * SimulationControl extends SimulationResponse with setter-based mutation and
 * therefore represents writable kernel-side experiment controls.
 */
class SimulationControl: public SimulationResponse {
public:
    using DynamicEnabledCondition = std::function<bool()>;

    SimulationControl(std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false,  bool isClass=false, bool isEnum=false)
        : SimulationResponse(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
	}
	std::string show() const {
		std::string msg = "classname="+_className+ ", elementName="+_elementName+", name=\""+_propertyName+"\"";
		if (_readonly) {
			msg += " (readonly)";
		}
		//msg += ", type="+_propertyType;
		msg += ", value="+getValue();
		return msg;
	}
	bool isReadOnly() const { return _readonly; }
	/**
	 * @brief Evaluates the optional dynamic enabled-state predicate.
	 *
	 * A control without a predicate is enabled.  Predicates are evaluated on
	 * every query, so the result always reflects the current model state.  An
	 * exception raised by a predicate is intentionally propagated to the caller;
	 * predicates are kernel code and their failures must remain diagnosable.
	 */
	bool isEnabled() const {
		return !_dynamicEnabledCondition || _dynamicEnabledCondition();
	}
	bool hasDynamicEnabledCondition() const {
		return static_cast<bool>(_dynamicEnabledCondition);
	}
	void setDynamicEnabled(DynamicEnabledCondition condition) {
		_dynamicEnabledCondition = std::move(condition);
	}
	void clearDynamicEnabledCondition() {
		_dynamicEnabledCondition = nullptr;
	}
public:
    virtual void setValue(std::string value, bool remove=false) = 0;
    /**
     * @brief Returns nested SimulationControls exposed by this control.
     *
     * This is the kernel-facing API for traversing child controls belonging to
     * inline objects, references, or list elements represented by a control.
     */
    virtual List<SimulationControl*>* getChildSimulationControls(int index=0) { return nullptr; };
    virtual bool hasObjectInstance() const { return true; }
    virtual bool ensureObjectInstance() { return hasObjectInstance(); }
    virtual bool isModelDataDefinitionReference() const { return false; }
    virtual ModelDataDefinition* getReferencedModelDataDefinition() const { return nullptr; }
    // This method validates a proposed string value before GUI editors commit it.
    virtual bool validateProposedValue(const std::string& value, std::string& errorMessage) const {
        (void)value;
        errorMessage.clear();
        return true;
    }
    // This method exposes the preferred editor affordance for GUI-side property editing.
    virtual SimulationControlEditorHint preferredEditorHint() const { return _preferredEditorHint; }
    void setPreferredEditorHint(SimulationControlEditorHint hint) { _preferredEditorHint = hint; }
    // This method exposes the ModelDataDefinition represented by a class-list row, when any.
    //
    // It lets generic tooling classify list members themselves as editable references without
    // knowing the concrete owner class. Non ModelDataDefinition lists keep the default nullptr.
    virtual ModelDataDefinition* getListElementModelDataDefinition(int index) const {
        (void)index;
        return nullptr;
    }
    // This method exposes whether the property should be rendered as an inline expandable object tree.
    virtual bool supportsInlineExpansion() const { return getIsClass() && !getIsList(); }
    // This method exposes whether the property should be edited by the dedicated list editor.
    virtual bool supportsListEditor() const { return getIsList(); }
    virtual bool supportsPositionalListEditing() const { return false; }
    virtual std::string getListElementLabel() const { return "Item"; }
    virtual bool supportsListElementMove() const { return false; }
    virtual bool supportsListElementRemoval() const { return false; }
    virtual bool handlesListMoveReconciliation() const { return false; }
    virtual void moveListElement(int from, int to) {
        (void)from; (void)to;
        throw std::logic_error("List movement is not supported");
    }
    virtual void insertListValueAt(int index, const std::string& value) {
        (void)index; (void)value;
        throw std::logic_error("Positional list insertion is not supported");
    }
    virtual void replaceListValueAt(int index, const std::string& value) {
        (void)index; (void)value;
        throw std::logic_error("Positional list editing is not supported");
    }
    virtual void removeListValueAt(int index) {
        (void)index;
        throw std::logic_error("Positional list removal is not supported");
    }
    // This method exposes whether the property supports choosing an existing object instance.
    virtual bool supportsExistingObjectSelection() const { return false; }
    virtual bool supportsReferenceRemoval() const { return false; }
    virtual bool keepsExistingObjectChoicesWhenSet() const { return false; }
    // This method exposes whether the property supports creating a new object instance.
    virtual bool supportsObjectCreation() const { return false; }
    // This method exposes whether the property supports typed creation of a new list element.
    virtual bool supportsNewListElementCreation() const { return false; }
    // This method exposes which concrete element types can be created for a polymorphic list.
    //
    // A nullptr return means the list has no typed-creation contract and should use the legacy
    // single "create new element" action. Callers own the returned List when it is not nullptr.
    virtual List<std::string>* getCreatableListElementTypes() { return nullptr; }
    // This method exposes the concrete type currently accepted by a polymorphic list.
    //
    // Empty string means no concrete type has been selected yet. Implementations may lock the
    // current type once the list has members, while still allowing it to be configured while empty.
    virtual std::string getCurrentListElementType() const { return ""; }
    // This method configures the concrete type currently accepted by a polymorphic list.
    //
    // The default implementation rejects the operation. Implementations that support it should
    // validate the requested type against getCreatableListElementTypes() and their own invariants.
    virtual bool setCurrentListElementType(const std::string& typeName) {
        (void)typeName;
        return false;
    }
    // This method exposes whether the property is an inline object (and not a ModelDataDefinition reference).
    virtual bool isInlineObjectProperty() const {
        return supportsInlineExpansion() && !isModelDataDefinitionReference();
    }
    // Opt-in for reference properties whose referenced object's controls should
    // appear beneath the reference in the Property Editor.
    virtual bool supportsReferenceChildEditing() const { return false; }
    // This method provides an explicit object-creation operation for class-like properties.
    virtual bool createObjectInstance(const std::string& value = "") {
        (void)value;
        return false;
    }
    virtual List<std::string>* getCreatableReferenceTypes() { return nullptr; }
    virtual std::string getCurrentReferenceType() const { return ""; }
    virtual bool setCurrentReferenceType(const std::string& typeName) {
        (void)typeName;
        return false;
    }
    virtual bool createObjectInstanceOfType(const std::string& typeName, const std::string& value = "") {
        if (typeName.empty()) {
            return createObjectInstance(value);
        }
        (void)value;
        return false;
    }
    // This method provides an explicit typed list-element creation operation for list-like properties.
    virtual bool createNewListElement(const std::string& value = "") {
        (void)value;
        return false;
    }
    // This method creates a list element of a requested concrete type.
    //
    // The default keeps old controls working: when no concrete type is provided, it delegates to
    // createNewListElement(); otherwise the operation is unsupported.
    virtual bool createNewListElementOfType(const std::string& typeName, const std::string& value = "") {
        if (typeName.empty()) {
            return createNewListElement(value);
        }
        (void)value;
        return false;
    }
    virtual List<SimulationControl*>* getEditableChildSimulationControls(int index=0) {
        if (supportsInlineExpansion() && !hasObjectInstance()) {
            if (!supportsObjectCreation()) {
                return nullptr;
            }
            if (!ensureObjectInstance()) {
                return nullptr;
            }
        }
        return getChildSimulationControls(index);
    }
protected:
	void _ensureWritable(const char* operation) const {
		if (_readonly) {
			throw std::logic_error(std::string("Cannot ") + operation + " readonly SimulationControl \"" + _propertyName + "\"");
		}
	}
	bool _readonly = false;
    SimulationControlEditorHint _preferredEditorHint = SimulationControlEditorHint::Default;
	DynamicEnabledCondition _dynamicEnabledCondition;
};

// -----------------------------------------------------------

template<typename Class, typename T>
std::function<T()> DefineSimulationGetter(Class* object, T(Class::*function)() const) {
	return std::bind(function, object);
}

template<typename Class, typename T>
std::function<T()> DefineSimulationGetter(Class* object, T(Class::*function)()) {
	return std::bind(function, object);
}

template<typename Class, typename T>
std::function<void(T)> DefineSimulationSetter(Class* object, void (Class::*function)(T)) {
	return std::bind(function, object, std::placeholders::_1);
}

typedef std::function<std::string()> GetterString;
typedef std::function<void(std::string)> SetterString;
typedef std::function<bool(const std::string&, std::string&)> ValidatorString;
class SimulationControlString: public SimulationControl {
public:
//	SimulationControlString(GetterString getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlString(getter, nullptr, className, propertyName, whatsThis);
//	}
    SimulationControlString(GetterString getter, SetterString setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false, ValidatorString validator=nullptr) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum) {
		_getter= getter;
		_setter = setter;
        _validator = validator;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<std::string>();
	}
public:
	virtual std::string getValue() const override { return _getter(); }
    virtual bool validateProposedValue(const std::string& value, std::string& errorMessage) const override {
        if (!_validator) {
            errorMessage.clear();
            return true;
        }
        return _validator(value, errorMessage);
    }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlString setter is not defined");
		}
		_setter(value);
	};
private:
	GetterString _getter;
	SetterString _setter;
    ValidatorString _validator;
};

typedef std::function<SourceCodeString()> GetterSourceCodeString;
typedef std::function<void(SourceCodeString)> SetterSourceCodeString;
class SimulationControlSourceCodeString: public SimulationControl {
public:
    SimulationControlSourceCodeString(GetterSourceCodeString getter, SetterSourceCodeString setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false, ValidatorString validator=nullptr) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum) {
        _getter = getter;
        _setter = setter;
        _validator = validator;
        _readonly = setter == nullptr;
        _propertyType = Util::TypeOf<SourceCodeString>();
        _preferredEditorHint = SimulationControlEditorHint::CodeEditor;
	}
public:
    virtual std::string getValue() const override { return _getter().str(); }
    virtual bool validateProposedValue(const std::string& value, std::string& errorMessage) const override {
        if (!_validator) {
            errorMessage.clear();
            return true;
        }
        return _validator(value, errorMessage);
    }
    virtual void setValue(std::string value, bool remove=false) override {
        (void)remove;
        _ensureWritable("set value of");
        if (!_setter) {
            throw std::logic_error("SimulationControlSourceCodeString setter is not defined");
        }
        _setter(SourceCodeString(std::move(value)));
    };
private:
    GetterSourceCodeString _getter;
    SetterSourceCodeString _setter;
    ValidatorString _validator;
};


// -----------------------------------------------------------

typedef std::function<double()> GetterDouble;
typedef std::function<void(double)> SetterDouble;

class SimulationResponseDouble: public SimulationResponse {
public:
    SimulationResponseDouble(GetterDouble getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false)
        : SimulationResponse(className, elementName, propertyName, whatsThis, isList, isClass, isEnum) {
        _getter = getter;
        _propertyType = Util::TypeOf<double>();
    }
public:
    virtual std::string getValue() const override { return std::to_string(_getter()); }
private:
    GetterDouble _getter;
};

class SimulationControlDouble: public SimulationControl {
public:
//	SimulationControlDouble(GetterDouble getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlDouble(getter, nullptr, className, propertyName, whatsThis);
//	}
    SimulationControlDouble(GetterDouble getter, SetterDouble setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<double>();
	}
public:
	virtual std::string getValue() const override { return std::to_string(_getter()); }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlDouble setter is not defined");
		}
		_setter(std::stod(value));
	};
private:
	GetterDouble _getter;
	SetterDouble _setter;
};

// -----------------------------------------------------------

typedef std::function<bool()> GetterBool;
typedef std::function<void(bool)> SetterBool;
class SimulationControlBool: public SimulationControl {
public:
//	SimulationControlBool(GetterBool getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlBool(getter, nullptr, className, propertyName, whatsThis);
//	}
    SimulationControlBool(GetterBool getter, SetterBool setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<bool>();
	}
public:
	virtual std::string getValue() const override { return std::to_string(_getter()); }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlBool setter is not defined");
		}
		std::istringstream auxStr(value);
		auxStr >> std::boolalpha;
		bool boolVal = false;
		if (!(auxStr >> boolVal)) {
			boolVal = std::stoi(value) != 0;
		}
		_setter(boolVal);
	};
private:
	GetterBool _getter;
	SetterBool _setter;
};


// -----------------------------------------------------------

typedef std::function<unsigned int()> GetterUInt;
typedef std::function<void(unsigned int)> SetterUInt;
class SimulationControlUInt: public SimulationControl {
public:
//	SimulationControlUInt(GetterUInt getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlUInt(getter, nullptr, className, propertyName, whatsThis);
//	}
    SimulationControlUInt(GetterUInt getter, SetterUInt setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<unsigned int>();
	}
public:
	virtual std::string getValue() const override { return std::to_string(_getter()); }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlUInt setter is not defined");
		}
		_setter(std::stoul(value));
	};
private:
	GetterUInt _getter;
	SetterUInt _setter;
};

// -----------------------------------------------------------

typedef std::function<unsigned short()> GetterUShort;
typedef std::function<void(unsigned short)> SetterUShort;
class SimulationControlUShort: public SimulationControl {
public:
//	SimulationControlUShort(GetterUShort getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlUShort(getter, nullptr, className, propertyName, whatsThis);
//	}
	    SimulationControlUShort(GetterUShort getter, SetterUShort setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
			_getter= getter;
			_setter = setter;
			_readonly = setter == nullptr;
			_propertyType = Util::TypeOf<unsigned short>();
		}
public:
	virtual std::string getValue() const override { return std::to_string(_getter()); }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlUShort setter is not defined");
		}
		_setter(std::stoul(value));
	};
private:
	GetterUShort _getter;
	SetterUShort _setter;
};


// -----------------------------------------------------------

typedef std::function<int()> GetterInt;
typedef std::function<void(int)> SetterInt;
class SimulationControlInt: public SimulationControl {
public:
//	SimulationControlInt(GetterInt getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlInt(getter, nullptr, className, propertyName, whatsThis);
//	}
	    SimulationControlInt(GetterInt getter, SetterInt setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
			_getter= getter;
			_setter = setter;
			_readonly = setter == nullptr;
			_propertyType = Util::TypeOf<int>();
		}
public:
	virtual std::string getValue() const override { return std::to_string(_getter()); }
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlInt setter is not defined");
		}
		_setter(std::stoi(value));
	};
private:
	GetterInt _getter;
	SetterInt _setter;
};

// -----------------------------------------------------------

typedef std::function<Util::TimeUnit()> GetterTimeUnit;
typedef std::function<void(Util::TimeUnit)> SetterTimeUnit;
class SimulationControlTimeUnit: public SimulationControl {
public:
//	SimulationControlTimeUnit(GetterTimeUnit getter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="") : SimulationControl(className, elementName, propertyName, whatsThis) {
//		SimulationControlTimeUnit(getter, nullptr, className, propertyName, whatsThis);
//	}
    SimulationControlTimeUnit(GetterTimeUnit getter, SetterTimeUnit setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<Util::TimeUnit>();
	}
public:
	virtual std::string getValue() const override {
		int intVal = static_cast<int>(_getter());
		return std::to_string(intVal);
	}
    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlTimeUnit setter is not defined");
		}
		int intVal = std::stoul(value);
		_setter(static_cast<Util::TimeUnit>(intVal));
    };
private:
	GetterTimeUnit _getter;
	SetterTimeUnit _setter;
};


template <typename T>
using GetterGeneric = std::function<T()>;
template <typename T>
using SetterGeneric = std::function<void(T)>;
template <typename T>
using AdderGeneric = std::function<void(T)>;
template <typename T>
using RemoverGeneric = std::function<void(T)>;

template <typename T>
class SimulationControlGeneric: public SimulationControl {
public:
    SimulationControlGeneric(GetterGeneric<T> getter, SetterGeneric<T> setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<T>();
	}
public:
	virtual std::string getValue() const override {
		T tVal = static_cast<T>(_getter());

		std::string strVal;
		std::ostringstream auxStr;
		auxStr << tVal;
		strVal = auxStr.str();

		return strVal;
	}

    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlGeneric setter is not defined");
		}
		if constexpr (std::is_same_v<T, std::string>) {
			_setter(value);
		} else if constexpr (std::is_same_v<T, bool>) {
			const auto first = value.find_first_not_of(" \t\n\r");
			const auto last = value.find_last_not_of(" \t\n\r");
			const std::string normalized = first == std::string::npos
				? "" : value.substr(first, last - first + 1);
			if (normalized == "true" || normalized == "1") {
				_setter(true);
			} else if (normalized == "false" || normalized == "0") {
				_setter(false);
			} else {
				throw std::invalid_argument("Invalid boolean property value: " + value);
			}
		} else {
			std::istringstream auxStr(value);
			T tVal{};
			auxStr >> tVal;
			_setter(static_cast<T>(tVal));
		}
    };

private:
	GetterGeneric<T> _getter;
	SetterGeneric<T> _setter;
};

// @ToDo: (pequena alteração): remove typename E
template <typename T, typename E>
class SimulationControlGenericEnum: public SimulationControl {
public:
    SimulationControlGenericEnum(GetterGeneric<T> getter, SetterGeneric<T> setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=false, bool isEnum=true) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		static_assert(std::is_enum<T>::value, "SimulationControlGenericEnum requires T to be an enum");
		_getter= getter;
		_setter = setter;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<T>();
        _isEnum=true;
	}
public:
	virtual std::string getValue() const override {
		int intVal = static_cast<int>(_getter());
		int max_i = static_cast<int>(T::num_elements);
		if (intVal < 0 || intVal >= max_i) {
			return "";
		}
		return E::convertEnumToStr(static_cast<T>(intVal));
	}

	    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlGenericEnum setter is not defined");
		}
		int intVal = std::stoul(value);
		_setter(static_cast<T>(intVal));
	};

    virtual List<std::string>* getStrValues() override {
        List<std::string>* strOptions = new List<std::string>();
        int max_i = static_cast<int>(T::num_elements);;
		for (int i=0; i<max_i; i++) {
            std::string value = E::convertEnumToStr((T)i);
            strOptions->insert(value);
        }
        return strOptions;
    }

private:
	GetterGeneric<T> _getter;
	SetterGeneric<T> _setter;
};

// @ToDo: (pequena alteração): remove typename C
template <typename T, typename M, typename C>
class SimulationControlGenericClass: public SimulationControl {
public:
    using Creator = std::function<T(M, const std::string&)>;
    using NameResolver = std::function<T(const std::string&)>;
    using ChoicesProvider = std::function<List<std::string>*()>;
    using CreatableTypesProvider = std::function<List<std::string>*()>;
    SimulationControlGenericClass(M model, GetterGeneric<T> getter, SetterGeneric<T> setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=true, bool isEnum=false, Creator creator=nullptr, bool includeDerivedTypes=false, bool inlineObjectProperty=false, NameResolver nameResolver=nullptr, ChoicesProvider choicesProvider=nullptr, CreatableTypesProvider creatableTypesProvider=nullptr, bool keepsChoicesWhenSet=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		static_assert(std::is_pointer<T>::value, "SimulationControlGenericClass requires pointer type T");
		_model = model;
		_getter= getter;
		_setter = setter;
        _creator = creator;
        _includeDerivedTypes = includeDerivedTypes;
        _inlineObjectProperty = inlineObjectProperty;
        _nameResolver = nameResolver;
        _choicesProvider = choicesProvider;
        _creatableTypesProvider = creatableTypesProvider;
        _keepsChoicesWhenSet = keepsChoicesWhenSet;
		_readonly = setter == nullptr;
		_propertyType = Util::TypeOf<C>();
	}
public:
	virtual std::string getValue() const override {
		T tVal = static_cast<T>(_getter());
        std::string strVal;

        if (tVal != nullptr) {
            strVal = tVal->getName();
        } else {
			strVal = "";
        };

		return strVal;
	}

    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlGenericClass setter is not defined");
		}
        if (remove) {
            _setter(nullptr);
            return;
        }
		bool exists = false;
        // value.pop_back();
		T newVal;

		if (_nameResolver) {
			newVal = _nameResolver(value);
			exists = newVal != nullptr;
		} else if (_includeDerivedTypes) {
			for (C* compatible : _model->getDataManager()->template getDataDefinitionsAssignableTo<C>()) {
				if (compatible->getName() == value) {
						exists = true;
						newVal = compatible;
					break;
				}
			}
		} else {
			for (auto modeldata : *_model->getDataManager()->getDataDefinitionList(_propertyType)->list()) {
				if (modeldata->getName() == value) {
					exists = true;
					newVal = static_cast<T>(modeldata);
					break;
				};
			};
		}

		if (!exists) {
			if (_keepsChoicesWhenSet) {
				throw std::invalid_argument("ModelDataDefinition reference does not exist: " + value);
			}
			newVal = _creator ? _creator(_model, value) : new C(_model, value);
			if (newVal == nullptr) {
				throw std::logic_error("SimulationControlGenericClass creator returned null");
			}
			_model->getDataManager()->insert(newVal);
		}

		_setter(newVal);
	};

    virtual bool isModelDataDefinitionReference() const override { return true; }
    virtual ModelDataDefinition* getReferencedModelDataDefinition() const override {
        return static_cast<T>(_getter());
    }
    // This method marks class references as inline-expandable in the universal contract.
    virtual bool supportsInlineExpansion() const override { return true; }
    // This method marks class references as selectable from existing ModelDataDefinition instances.
    virtual bool supportsExistingObjectSelection() const override { return true; }
    // This selector contract also disables implicit creation when a supplied reference name is unresolved.
    virtual bool keepsExistingObjectChoicesWhenSet() const override { return _keepsChoicesWhenSet; }
    // Existing-object selectors represent non-owning references, so they may be
    // cleared without deleting the referenced definition from the model.
    virtual bool supportsReferenceRemoval() const override { return _keepsChoicesWhenSet && !_readonly; }
    // This method marks class references as creatable when writable.
    virtual bool supportsObjectCreation() const override { return !_readonly; }
    virtual List<std::string>* getCreatableReferenceTypes() override {
        if (_creatableTypesProvider) return _creatableTypesProvider();
        return nullptr;
    }
    // Internal references can expose their child controls inline while remaining
    // read-only as references, so the GUI cannot replace or remove owned data.
    virtual bool isInlineObjectProperty() const override { return _inlineObjectProperty; }
    // Property Editor advanced editing experiment, step 1:
    // ModelDataDefinition references must report whether the referenced object
    // actually exists. Previously the base implementation always returned true,
    // so the GUI could not distinguish "empty reference" from "loaded object".
    // Revert this override to restore the old always-available reference behavior.
    virtual bool hasObjectInstance() const override {
        return static_cast<T>(_getter()) != nullptr;
    }
    // Property Editor advanced editing experiment, step 1:
    // Do not auto-create ModelDataDefinition references while expanding the tree.
    // Unlike inline helper objects, Queue/Resource/Set references need an explicit
    // name or an existing target chosen by the user before creation is safe.
    // Revert this override if implicit expansion should create references again.
    virtual bool ensureObjectInstance() override {
        return hasObjectInstance();
    }
    // This method performs explicit object creation for class references.
    virtual bool createObjectInstance(const std::string& value = "") override {
        _ensureWritable("create instance for");
        std::string name = value;
        if (name.empty()) {
            name = getValue();
        }
        if (name.empty()) {
            return false;
        }
        T created = _creator ? _creator(_model, name) : new C(_model, name);
        if (created == nullptr) throw std::logic_error("SimulationControlGenericClass creator returned null");
        _model->getDataManager()->insert(created);
        _setter(created);
        return hasObjectInstance();
    }

    virtual bool createObjectInstanceOfType(const std::string& typeName, const std::string& value = "") override {
        if (typeName.empty()) return createObjectInstance(value);
        if (_creatableTypesProvider) {
            std::unique_ptr<List<std::string>> types(_creatableTypesProvider());
            bool supported = false;
            if (types) {
                for (const std::string& type : *types->list()) {
                    if (type == typeName) {
                        supported = true;
                        break;
                    }
                }
            }
            if (!supported) return false;
        } else if (typeName != _propertyType) {
            return false;
        }
        return createObjectInstance(value);
    }

    virtual List<std::string>* getStrValues() override {
        if (_choicesProvider) {
            return _choicesProvider();
        }
        List<std::string>* strOptions = new List<std::string>();
		if (_includeDerivedTypes) {
			for (C* compatible : _model->getDataManager()->template getDataDefinitionsAssignableTo<C>()) {
				strOptions->insert(compatible->getName());
			}
		} else {
			for (auto modeldata : *_model->getDataManager()->getDataDefinitionList(_propertyType)->list()) {
				if (modeldata != nullptr) strOptions->insert(modeldata->getName());
			}
		}
        return strOptions;
    }

    virtual List<SimulationControl*>* getChildSimulationControls(int index=0) override {
        T tVal = static_cast<T>(_getter());

        if (tVal) {
            return tVal->getSimulationControls();
        } else {
            return nullptr;
        }
    }

private:
	M _model;
	GetterGeneric<T> _getter;
	SetterGeneric<T> _setter;
    Creator _creator;
    bool _includeDerivedTypes{false};
    bool _inlineObjectProperty{false};
    NameResolver _nameResolver;
    ChoicesProvider _choicesProvider;
    CreatableTypesProvider _creatableTypesProvider;
    bool _keepsChoicesWhenSet{false};
};

// @ToDo: (pequena alteração): remove typename C
template <typename T, typename M, typename C>
class SimulationControlGenericClassNotDC: public SimulationControl {
public:
    using Creator = std::function<T(M)>;
    using NamedCreator = std::function<T(M, const std::string&)>;
    SimulationControlGenericClassNotDC(M model, GetterGeneric<T> getter, SetterGeneric<T> setter, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=false, bool isClass=true, bool isEnum=false, Creator creator=nullptr, NamedCreator namedCreator=nullptr) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		static_assert(std::is_pointer<T>::value, "SimulationControlGenericClassNotDC requires pointer type T");
        _model = model;
        _getter= getter;
        _setter = setter;
        _creator = creator;
        _namedCreator = namedCreator;
        _readonly = setter == nullptr;
        _propertyType = Util::TypeOf<C>();
    }
public:
    virtual std::string getValue() const override {
        T tVal = static_cast<T>(_getter());
        std::string strVal;

        if (tVal != nullptr) {
            strVal = tVal->getName();
        } else {
            strVal = "";
        };

        return strVal;
    }

    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable("set value of");
		if (!_setter) {
			throw std::logic_error("SimulationControlGenericClassNotDC setter is not defined");
		}
        T newVal = _createNewInstance(value);

        _setter(newVal);
    };

    virtual bool hasObjectInstance() const override {
        return static_cast<T>(_getter()) != nullptr;
    }
    // This method marks inline class payloads as expandable in the universal contract.
    virtual bool supportsInlineExpansion() const override { return true; }
    // This method marks inline class payloads as creatable when writable.
    virtual bool supportsObjectCreation() const override { return !_readonly; }
    // This method marks inline class payloads as non-reference object payloads.
    virtual bool isInlineObjectProperty() const override { return true; }

    virtual bool ensureObjectInstance() override {
		_ensureWritable("ensure instance of");
		if (!_setter) {
			throw std::logic_error("SimulationControlGenericClassNotDC setter is not defined");
		}

        T current = static_cast<T>(_getter());
        if (current != nullptr) {
            return true;
        }

        T newVal;
        newVal = _createNewInstance("");
        _setter(newVal);
        return static_cast<T>(_getter()) != nullptr;
    }
    // This method performs explicit object creation for non-DataManager classes.
    virtual bool createObjectInstance(const std::string& value = "") override {
        if (value.empty()) {
            return ensureObjectInstance();
        }
        setValue(value, false);
        return hasObjectInstance();
    }

    virtual List<SimulationControl*>* getChildSimulationControls(int index=0) override {
        T tVal = static_cast<T>(_getter());

        if (tVal) {
            return tVal->getSimulationControls();
        } else {
            return nullptr;
        }
    }

private:
    T _createNewInstance(const std::string& value) const {
        if (_namedCreator != nullptr) {
            return _namedCreator(_model, value);
        }
        if (_creator != nullptr) {
            return _creator(_model);
        }
        return new C(_model, value);
    }

private:
    M _model;
    GetterGeneric<T> _getter;
    SetterGeneric<T> _setter;
    Creator _creator;
    NamedCreator _namedCreator;
};

template <typename T, typename M, typename C>
class SimulationControlGenericList: public SimulationControl {
public:
    SimulationControlGenericList(M model, GetterGeneric<List<T>*> getter, AdderGeneric<T> adder, RemoverGeneric<T> remover, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=true, bool isClass=false, bool isEnum=false) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		_model = model;
		_getter= getter;
		_adder = adder;
        _remover = remover;
		_readonly = adder == nullptr;
		_propertyType = Util::TypeOf<C>();
	}
public:
	virtual std::string getValue() const override {
		List<T>* tVal = static_cast<List<T>*>(_getter());
		std::string strVal = std::to_string(tVal->size()) + " Items";

		return strVal;
	}

    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable(remove ? "remove value from" : "add value to");
        T newVal{};
		if constexpr (std::is_same_v<T, std::string>) {
			newVal = value;
		} else {
			std::istringstream auxStr(value);
			auxStr >> newVal;
			newVal = static_cast<T>(newVal);
		}

	        if (remove) {
				if (!_remover) {
					throw std::logic_error("SimulationControlGenericList remover is not defined");
				}
	            _remover(newVal);
	        } else {
				if (!_adder) {
					throw std::logic_error("SimulationControlGenericList adder is not defined");
				}
	            bool exists = false;
				List<T>* tVal = static_cast<List<T>*>(_getter());
	            for (auto element : *tVal->list()) {
					std::ostringstream auxElement;
					auxElement << element;
	                if (value == auxElement.str()) {
	                    exists = true;
	                    break;
	                }
	            }

            if (!exists) {
                _adder(newVal);
            }
        }
    };

    virtual List<std::string>* getStrValues() override {
        List<T>* tVal = static_cast<List<T>*>(_getter());
        List<std::string>* strOptions = new List<std::string>();

        for (auto element : *tVal->list()) {
            std::string strVal;
            std::ostringstream auxStr;
            auxStr << element;
            strVal = auxStr.str();

            strOptions->insert(strVal);
        }
        return strOptions;
    }
    // This method marks scalar lists as editable through the list editor in the universal contract.
    virtual bool supportsListEditor() const override { return true; }
    virtual bool supportsPositionalListEditing() const override { return std::is_same_v<T, std::string> && !_readonly; }
    virtual bool supportsListElementMove() const override { return !_readonly; }
    virtual void moveListElement(int from, int to) override {
        _ensureWritable("move list element for");
        auto* values = _getter()->list();
        if (from < 0 || to < 0 || static_cast<std::size_t>(from) >= values->size() || static_cast<std::size_t>(to) >= values->size()) throw std::out_of_range("list index");
        if (from == to) return;
        auto source = std::next(values->begin(), from);
        auto destination = std::next(values->begin(), to);
        if (from < to) ++destination;
        values->splice(destination, *values, source);
    }
    virtual bool supportsNewListElementCreation() const override { return supportsPositionalListEditing(); }
    virtual bool createNewListElement(const std::string& value = "") override {
        if constexpr (std::is_same_v<T, std::string>) {
            _ensureWritable("create list element for");
            _adder(value);
            return true;
        }
        return false;
    }
    virtual void replaceListValueAt(int index, const std::string& value) override {
        if constexpr (std::is_same_v<T, std::string>) {
            _ensureWritable("edit list element for");
            List<T>* values = _getter();
            if (index < 0 || static_cast<std::size_t>(index) >= values->size()) {
                throw std::out_of_range("list index");
            }
            values->setAtRank(index, value);
        } else {
            SimulationControl::replaceListValueAt(index, value);
        }
    }

private:
	M _model;
	GetterGeneric<List<T>*> _getter;
	AdderGeneric<T> _adder;
    RemoverGeneric<T> _remover;
};

template <typename T, typename M, typename C>
class SimulationControlGenericListPointer: public SimulationControl {
public:
    using Creator = std::function<T(M, const std::string&)>;
    using ListMoveHandler = std::function<void(int, int)>;
    using TypedCreator = std::function<T(M)>;
    using ElementTypeNamesGetter = std::function<std::vector<std::string>()>;
    using CurrentElementTypeGetter = std::function<std::string()>;
    using CurrentElementTypeSetter = std::function<bool(const std::string&)>;
    using TypedNamedCreator = std::function<T(M, const std::string&, const std::string&)>;
    using ListElementDataDefinitionGetter = std::function<ModelDataDefinition*(int)>;
    SimulationControlGenericListPointer(M model, GetterGeneric<List<T>*> getter, AdderGeneric<T> adder, RemoverGeneric<T> remover, std::string className, std::string elementName, std::string propertyName, std::string whatsThis="", bool isList=true, bool isClass=true, bool isEnum=false, Creator creator=nullptr, TypedCreator typedCreator=nullptr, ElementTypeNamesGetter elementTypeNamesGetter=nullptr, CurrentElementTypeGetter currentElementTypeGetter=nullptr, CurrentElementTypeSetter currentElementTypeSetter=nullptr, TypedNamedCreator typedNamedCreator=nullptr, ListElementDataDefinitionGetter listElementDataDefinitionGetter=nullptr) : SimulationControl(className, elementName, propertyName, whatsThis, isList, isClass, isEnum){
		static_assert(std::is_pointer<T>::value, "SimulationControlGenericListPointer requires pointer type T");
        _model = model;
        _getter= getter;
        _adder = adder;
        _remover = remover;
        _creator = creator;
        _typedCreator = typedCreator;
        _elementTypeNamesGetter = elementTypeNamesGetter;
        _currentElementTypeGetter = currentElementTypeGetter;
        _currentElementTypeSetter = currentElementTypeSetter;
        _typedNamedCreator = typedNamedCreator;
        _listElementDataDefinitionGetter = listElementDataDefinitionGetter;
        _readonly = adder == nullptr;
        _propertyType = Util::TypeOf<C>();
    }
public:
    virtual std::string getValue() const override {
        List<T>* tVal = static_cast<List<T>*>(_getter());
        std::string strVal = std::to_string(tVal->size()) + " Items";

        return strVal;
    }

	    virtual void setValue(std::string value, bool remove=false) override {
		_ensureWritable(remove ? "remove value from" : "add value to");
		List<T>* tVal = static_cast<List<T>*>(_getter());
		T existingVal = nullptr;
		for (auto element : *tVal->list()) {
			if (element != nullptr && element->getName() == value) {
				existingVal = element;
				break;
			}
		}

	        if (remove) {
				if (!_remover) {
					throw std::logic_error("SimulationControlGenericListPointer remover is not defined");
				}
				if (existingVal != nullptr) {
					_remover(existingVal);
				}
	        } else {
				if (!_adder) {
					throw std::logic_error("SimulationControlGenericListPointer adder is not defined");
				}
	            if (existingVal == nullptr) {
                    if (!createNewListElement(value)) {
                        throw std::logic_error("SimulationControlGenericListPointer could not create a new list element");
                    }
            }
        }
    };
    // This method marks pointer lists as editable through the list editor in the universal contract.
    virtual bool supportsListEditor() const override { return true; }
    virtual bool supportsListElementMove() const override { return !_readonly; }
    virtual bool supportsListElementRemoval() const override { return !_readonly && _remover != nullptr; }
    virtual void removeListValueAt(int index) override {
        _ensureWritable("remove list element from");
        List<T>* values = _getter();
        if (index < 0 || static_cast<std::size_t>(index) >= values->size()) {
            throw std::out_of_range("list index");
        }
        if (!_remover) {
            throw std::logic_error("SimulationControlGenericListPointer remover is not defined");
        }
        _remover(values->getAtRank(static_cast<unsigned int>(index)));
    }
    virtual bool handlesListMoveReconciliation() const override { return static_cast<bool>(_listMoveHandler); }
    void setListMoveHandler(ListMoveHandler handler) { _listMoveHandler = std::move(handler); }
    virtual void moveListElement(int from, int to) override {
        _ensureWritable("move list element for");
        auto* values = _getter()->list();
        if (from < 0 || to < 0 || static_cast<std::size_t>(from) >= values->size() || static_cast<std::size_t>(to) >= values->size()) throw std::out_of_range("list index");
        if (from == to) return;
        if (_listMoveHandler) {
            _listMoveHandler(from, to);
            return;
        }
        auto source = std::next(values->begin(), from);
        auto destination = std::next(values->begin(), to);
        if (from < to) ++destination;
        values->splice(destination, *values, source);
    }
    // This method marks pointer lists as supporting explicit typed element creation when writable.
    virtual bool supportsNewListElementCreation() const override { return !_readonly; }
    // This method exposes concrete types for polymorphic pointer lists such as Set members.
    //
    // When no provider is configured, the list keeps the legacy single-type creation behavior.
    virtual List<std::string>* getCreatableListElementTypes() override {
        if (_elementTypeNamesGetter == nullptr) {
            return nullptr;
        }
        List<std::string>* types = new List<std::string>();
        for (const std::string& typeName : _elementTypeNamesGetter()) {
            if (!typeName.empty()) {
                types->insert(typeName);
            }
        }
        return types;
    }
    // This method reports the selected concrete type for typed polymorphic lists.
    virtual std::string getCurrentListElementType() const override {
        if (_currentElementTypeGetter != nullptr) {
            return _currentElementTypeGetter();
        }
        return "";
    }
    // This method lets the GUI configure the selected concrete type before creating members.
    virtual bool setCurrentListElementType(const std::string& typeName) override {
        if (_currentElementTypeSetter == nullptr) {
            return false;
        }
        return _currentElementTypeSetter(typeName);
    }
    // This method creates and inserts a typed list element using the configured creator or the default constructor path.
    virtual bool createNewListElement(const std::string& value = "") override {
        if (_typedNamedCreator != nullptr) {
            return createNewListElementOfType(getCurrentListElementType(), value);
        }
        _ensureWritable("create list element for");
        if (!_adder) {
            throw std::logic_error("SimulationControlGenericListPointer adder is not defined");
        }
        T newVal = _createElement(value);
        if (newVal == nullptr) {
            return false;
        }
        _adder(newVal);
        return true;
    }
    // This method creates and inserts a member of a caller-selected concrete type.
    //
    // It is intentionally part of the control contract instead of GUI code so each kernel owner can
    // validate type compatibility, naming and model-registration rules in one place.
    virtual bool createNewListElementOfType(const std::string& typeName, const std::string& value = "") override {
        _ensureWritable("create typed list element for");
        if (!_adder) {
            throw std::logic_error("SimulationControlGenericListPointer adder is not defined");
        }
        if (_typedNamedCreator == nullptr) {
            return SimulationControl::createNewListElementOfType(typeName, value);
        }
        std::string effectiveTypeName = typeName;
        if (effectiveTypeName.empty()) {
            effectiveTypeName = getCurrentListElementType();
        }
        if (effectiveTypeName.empty()) {
            return false;
        }
        if (_currentElementTypeSetter != nullptr && !_currentElementTypeSetter(effectiveTypeName)) {
            return false;
        }
        T newVal = _typedNamedCreator(_model, effectiveTypeName, value);
        if (newVal == nullptr) {
            return false;
        }
        _adder(newVal);
        return true;
    }

    virtual List<SimulationControl*>* getChildSimulationControls(int index=0) override {
	        List<T>* tVal = static_cast<List<T>*>(_getter());
	        T selectedElement = nullptr;

        int current_index = 0;
        for (auto element : *tVal->list()) {
            if (current_index == index) {
                selectedElement = element;
            }
            current_index++;
        }

        if (selectedElement) {
            if constexpr (requires(T element, M model) { element->ensureSimulationControls(model); }) {
                selectedElement->ensureSimulationControls(_model);
            }
            return selectedElement->getSimulationControls();
        } else {
            return nullptr;
        }
    }

    virtual ModelDataDefinition* getListElementModelDataDefinition(int index) const override {
        if (_listElementDataDefinitionGetter == nullptr) {
            return nullptr;
        }
        return _listElementDataDefinitionGetter(index);
    }

    virtual List<std::string>* getStrValues() override {
        List<T>* tVal = static_cast<List<T>*>(_getter());
        List<std::string>* strOptions = new List<std::string>();

        for (auto element : *tVal->list()) {
            std::string strVal;
            if (element != nullptr) {
                strVal = element->getName();
            } else {
                strVal = "";
            };

            strOptions->insert(strVal);
        }
        return strOptions;
    }

private:
    T _createElement(const std::string& value) const {
        if (_typedCreator != nullptr) {
            return _typedCreator(_model);
        }
        if (_creator != nullptr) {
            return _creator(_model, value);
        }
        return new C(_model, value);
    }

private:
    M _model;
	ListMoveHandler _listMoveHandler;
	GetterGeneric<List<T>*> _getter;
	AdderGeneric<T> _adder;
    RemoverGeneric<T> _remover;
    Creator _creator;
    TypedCreator _typedCreator;
    ElementTypeNamesGetter _elementTypeNamesGetter;
    CurrentElementTypeGetter _currentElementTypeGetter;
    CurrentElementTypeSetter _currentElementTypeSetter;
    TypedNamedCreator _typedNamedCreator;
    ListElementDataDefinitionGetter _listElementDataDefinitionGetter;
};

} // namespace GenesysKernel

// Temporary compatibility bridges during the namespace migration.
using GenesysKernel::SourceCodeString;
using GenesysKernel::PropertyGenesysBase;
using GenesysKernel::PropertyGenesys;
using GenesysKernel::SimulationResponse;
using GenesysKernel::SimulationControlEditorHint;
using GenesysKernel::SimulationControl;
using GenesysKernel::GetterString;
using GenesysKernel::SetterString;
using GenesysKernel::ValidatorString;
using GenesysKernel::SimulationControlString;
using GenesysKernel::GetterSourceCodeString;
using GenesysKernel::SetterSourceCodeString;
using GenesysKernel::SimulationControlSourceCodeString;
using GenesysKernel::GetterDouble;
using GenesysKernel::SetterDouble;
using GenesysKernel::SimulationResponseDouble;
using GenesysKernel::SimulationControlDouble;
using GenesysKernel::GetterBool;
using GenesysKernel::SetterBool;
using GenesysKernel::SimulationControlBool;
using GenesysKernel::GetterUInt;
using GenesysKernel::SetterUInt;
using GenesysKernel::SimulationControlUInt;
using GenesysKernel::GetterUShort;
using GenesysKernel::SetterUShort;
using GenesysKernel::SimulationControlUShort;
using GenesysKernel::GetterInt;
using GenesysKernel::SetterInt;
using GenesysKernel::SimulationControlInt;
using GenesysKernel::GetterTimeUnit;
using GenesysKernel::SetterTimeUnit;
using GenesysKernel::SimulationControlTimeUnit;
using GenesysKernel::GetterGeneric;
using GenesysKernel::SetterGeneric;
using GenesysKernel::AdderGeneric;
using GenesysKernel::RemoverGeneric;
using GenesysKernel::DefineSimulationGetter;
using GenesysKernel::DefineSimulationSetter;
using GenesysKernel::SimulationControlGeneric;
using GenesysKernel::SimulationControlGenericEnum;
using GenesysKernel::SimulationControlGenericClass;
using GenesysKernel::SimulationControlGenericClassNotDC;
using GenesysKernel::SimulationControlGenericList;
using GenesysKernel::SimulationControlGenericListPointer;
