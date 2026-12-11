#include "GenesysPropertyIntrospection.h"

#include <exception>

using namespace GenesysKernel;

namespace {

static std::vector<std::string> _copyStringList(List<std::string>* list) {
    std::vector<std::string> result;
    if (list == nullptr) {
        return result;
    }

    for (const std::string& value : *list->list()) {
        result.push_back(value);
    }

    delete list;
    return result;
}

static std::vector<GenesysKernel::SimulationControl*> _copyControlList(List<GenesysKernel::SimulationControl*>* list) {
    std::vector<GenesysKernel::SimulationControl*> result;
    if (list == nullptr) {
        return result;
    }

    for (GenesysKernel::SimulationControl* control : *list->list()) {
        result.push_back(control);
    }

    return result;
}

} // unnamed namespace

GenesysPropertyKind GenesysPropertyIntrospection::deduceKind(const GenesysKernel::SimulationControl* control) {
    if (control == nullptr) {
        return GenesysPropertyKind::Unknown;
    }

    if (control->getIsList()) {
        return GenesysPropertyKind::List;
    }
    if (control->getIsClass()) {
        return GenesysPropertyKind::Object;
    }

    const std::string typeName = control->propertyType();

    if (typeName == Util::TypeOf<Util::TimeUnit>()) {
        return GenesysPropertyKind::TimeUnit;
    }
    if (control->getIsEnum()) {
        return GenesysPropertyKind::Enum;
    }
    if (typeName == Util::TypeOf<bool>()) {
        return GenesysPropertyKind::Boolean;
    }
    if (typeName == Util::TypeOf<int>()) {
        return GenesysPropertyKind::Integer;
    }
    if (typeName == Util::TypeOf<unsigned int>()) {
        return GenesysPropertyKind::UnsignedInteger;
    }
    if (typeName == Util::TypeOf<unsigned short>()) {
        return GenesysPropertyKind::UnsignedShort;
    }
    if (typeName == Util::TypeOf<double>()) {
        return GenesysPropertyKind::Double;
    }
    if (typeName == Util::TypeOf<std::string>() || typeName == Util::TypeOf<GenesysKernel::SourceCodeString>()) {
        return GenesysPropertyKind::String;
    }

    return GenesysPropertyKind::Unknown;
}

GenesysPropertyDescriptor GenesysPropertyIntrospection::describe(GenesysKernel::SimulationControl* control) {
    GenesysPropertyDescriptor desc;
    if (control == nullptr) {
        return desc;
    }

    desc.control = control;
    desc.ownerClassName = control->getClassname();
    desc.ownerElementName = control->getElementName();
    desc.displayName = control->getName();
    desc.technicalTypeName = control->propertyType();
    desc.kind = deduceKind(control);
    desc.readOnly = control->isReadOnly();
    desc.enabled = control->isEnabled();
    desc.hasDynamicEnabledCondition = control->hasDynamicEnabledCondition();
    desc.isList = control->getIsList();
    desc.isClass = control->getIsClass();
    desc.isEnum = control->getIsEnum();
    // This block maps the explicit kernel contract flags into GUI-facing descriptor metadata.
    desc.supportsInlineExpansion = control->supportsInlineExpansion();
    desc.supportsListEditor = control->supportsListEditor();
    desc.supportsExistingObjectSelection = control->supportsExistingObjectSelection();
    desc.supportsReferenceRemoval = control->supportsReferenceRemoval();
    desc.keepsExistingObjectChoicesWhenSet = control->keepsExistingObjectChoicesWhenSet();
    desc.supportsObjectCreation = control->supportsObjectCreation();
    desc.supportsNewListElementCreation = control->supportsNewListElementCreation();
    desc.editorHint = control->preferredEditorHint();
    desc.isInlineObject = control->isInlineObjectProperty();
    desc.isModelDataDefinitionReference = control->isModelDataDefinitionReference();
    desc.currentValue = control->getValue();

    desc.choices = _copyStringList(control->getStrValues());
    desc.currentReferenceType = control->getCurrentReferenceType();
    desc.creatableReferenceTypes = _copyStringList(control->getCreatableReferenceTypes());
    desc.currentListElementType = control->getCurrentListElementType();
    desc.creatableListElementTypes = _copyStringList(control->getCreatableListElementTypes());

    if (desc.kind == GenesysPropertyKind::TimeUnit && desc.choices.empty()) {
        for (int i = 0; i < static_cast<int>(Util::TimeUnit::num_elements); ++i) {
            desc.choices.push_back(
                Util::convertEnumToStr(static_cast<Util::TimeUnit>(i))
                );
        }
    }

    return desc;
}

std::vector<GenesysPropertyDescriptor> GenesysPropertyIntrospection::describe(List<GenesysKernel::SimulationControl*>* controls) {
    std::vector<GenesysPropertyDescriptor> result;
    if (controls == nullptr) {
        return result;
    }

    for (GenesysKernel::SimulationControl* control : *controls->list()) {
        result.push_back(describe(control));
    }
    return result;
}

bool GenesysPropertyIntrospection::setValue(
    GenesysKernel::SimulationControl* control,
    const std::string& value,
    bool remove,
    std::string* errorMessage
    ) {
    if (control == nullptr) {
        if (errorMessage != nullptr) {
            *errorMessage = "GenesysKernel::SimulationControl nulo";
        }
        return false;
    }

    try {
        control->setValue(value, remove);
        return true;
    } catch (const std::exception& e) {
        if (errorMessage != nullptr) {
            *errorMessage = e.what();
        }
        return false;
    } catch (...) {
        if (errorMessage != nullptr) {
            *errorMessage = "Erro desconhecido ao alterar propriedade";
        }
        return false;
    }
}

std::vector<GenesysKernel::SimulationControl*> GenesysPropertyIntrospection::children(
    GenesysKernel::SimulationControl* control,
    int index
    ) {
    if (control == nullptr) {
        return {};
    }
    return _copyControlList(control->getChildSimulationControls(index));
}
