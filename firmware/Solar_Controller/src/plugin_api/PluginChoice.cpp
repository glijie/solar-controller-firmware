#include "PluginChoice.h"
namespace SCPlugin {
bool choiceProposal(const Descriptor* d,const ChoiceEditor* e,uint8_t slot,const Config& existing,bool sameId,uint8_t legacyProfile,int16_t legacyPin,Config& out,int16_t& selected) {
  out={};selected=-1;
  if(!d||!e||slot>=SLOT_COUNT)return false;
  if(sameId && existing.version==d->configVersion)out=existing;
  else if(sameId && existing.version==0 && legacyProfile!=255) {
    if(!e->legacy(slot,legacyProfile,legacyPin,out))return false;
  } else if(sameId) return false; // unknown schema must not silently become defaults
  else if(!d->defaults(slot,out))return false;
  const char* reason=nullptr;
  return out.version==d->configVersion && out.length<=CONFIG_BYTES &&
    d->validateConfig(slot,out,reason) && e->read(slot,out,selected) && choiceAllowed(e,slot,selected);
}
bool applyChoice(const Descriptor* d,const ChoiceEditor* e,uint8_t slot,int16_t choice,Config& out) {
  const char* reason=nullptr;
  if(!d||!e||!choiceAllowed(e,slot,choice))return false;
  // This interim editor owns a complete one-field config; full multi-field schemas follow.
  Config c{};
  if(!e->write(slot,choice,c)||c.version!=d->configVersion||c.length>CONFIG_BYTES||
     !d->validateConfig(slot,c,reason))return false;
  out=c;return true;
}
EditorView editorView(const Descriptor* d) {
  return {d,d?findChoiceEditor(d->id):nullptr,findFieldEditor(d)};
}
uint8_t EditorView::count() const { return choice?1:fields?fields->count:0; }
Field EditorView::field(uint8_t slot,uint8_t index) const {
  if(!choice)return fields->fields[index];
  uint8_t n=0;const Choice* options=choice->options(slot,n);
  if(!options||n>32)n=0;
  return {"",choice->label,nullptr,-32768,32767,1,options,n};
}
bool EditorView::proposal(uint8_t slot,const Config& existing,bool same,uint8_t legacyProfile,int16_t legacyPin,Config& out) const {
  if(choice){int16_t selected=-1;return choiceProposal(driver,choice,slot,existing,same,legacyProfile,legacyPin,out,selected);}
  return fields&&fieldProposal(fields,slot,existing,same,out);
}
bool EditorView::read(uint8_t slot,const Config& config,uint8_t index,int32_t& value) const {
  if(choice){int16_t selected=-1;bool ok=choice->read(slot,config,selected);value=selected;return ok;}
  return fields&&fields->read(slot,config,index,value);
}
bool EditorView::write(uint8_t slot,const Config& existing,bool same,const int32_t* values,Config& out) const {
  if(choice)return values[0]>=-32768&&values[0]<=32767&&applyChoice(driver,choice,slot,(int16_t)values[0],out);
  Config proposal{};
  return fields&&fieldProposal(fields,slot,existing,same,proposal)&&applyFields(fields,slot,proposal,values,out);
}
}
