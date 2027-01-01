#pragma once
#include "PluginRegistry.h"
namespace SCPlugin {
// Pure data preparation for the UI or historical configuration migration; no hardware activation.
bool choiceProposal(const Descriptor*, const ChoiceEditor*, uint8_t slot,
                    const Config& existing, bool sameId, uint8_t legacyProfile,
                    int16_t legacyPin, Config& output, int16_t& selected);
bool applyChoice(const Descriptor*, const ChoiceEditor*, uint8_t slot, int16_t choice, Config&);
// Single view for existing slot-specific choice editors and multi-field editors.
struct EditorView {
  const Descriptor* driver;
  const ChoiceEditor* choice;
  const FieldEditor* fields;
  uint8_t count() const;
  Field field(uint8_t slot,uint8_t index) const;
  bool proposal(uint8_t slot,const Config& existing,bool same,uint8_t legacyProfile,int16_t legacyPin,Config& out) const;
  bool read(uint8_t slot,const Config&,uint8_t index,int32_t& value) const;
  bool write(uint8_t slot,const Config& existing,bool same,const int32_t* values,Config& out) const;
};
EditorView editorView(const Descriptor*);
}
