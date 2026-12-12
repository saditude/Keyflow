#pragma once

// Preserve the selector's readable name, value and default action for MSAA/UIA
// clients while keeping native button painting completely out of the control.
class ProfileSelectorAccessible final : public IAccessible {
    LONG references_=1;
    HWND hwnd_;
    IAccessible* standard_;
    LONG role_=ROLE_SYSTEM_COMBOBOX;
    UINT activate_=ProfileSelectorActivate;
    bool self(VARIANT child) const { return child.vt==VT_I4 && child.lVal==CHILDID_SELF; }
    HRESULT string(BSTR* value,const wchar_t* textValue) {
        if(!value) return E_POINTER; *value=SysAllocString(textValue); return *value ? S_OK : E_OUTOFMEMORY;
    }
public:
    ProfileSelectorAccessible(HWND hwnd,IAccessible* standard,LONG role=ROLE_SYSTEM_COMBOBOX,UINT activate=ProfileSelectorActivate):hwnd_(hwnd),standard_(standard),role_(role),activate_(activate) {}
    ~ProfileSelectorAccessible() { standard_->Release(); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) override {
        if(!result) return E_POINTER; *result=nullptr;
        if(id==IID_IUnknown || id==IID_IDispatch || id==IID_IAccessible) { *result=static_cast<IAccessible*>(this); AddRef(); return S_OK; }
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references_)); }
    ULONG STDMETHODCALLTYPE Release() override { LONG count=InterlockedDecrement(&references_); if(!count) delete this; return static_cast<ULONG>(count); }
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* value) override { return standard_->GetTypeInfoCount(value); }
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT index,LCID locale,ITypeInfo** value) override { return standard_->GetTypeInfo(index,locale,value); }
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID id,LPOLESTR* names,UINT count,LCID locale,DISPID* values) override { return standard_->GetIDsOfNames(id,names,count,locale,values); }
    HRESULT STDMETHODCALLTYPE Invoke(DISPID member,REFIID id,LCID locale,WORD flags,DISPPARAMS* args,VARIANT* result,EXCEPINFO* error,UINT* index) override { return standard_->Invoke(member,id,locale,flags,args,result,error,index); }
#define PROFILE_ACCESSIBLE_FORWARD(name,parameters,arguments) HRESULT STDMETHODCALLTYPE name parameters override { return standard_->name arguments; }
    PROFILE_ACCESSIBLE_FORWARD(get_accParent,(IDispatch** value),(value))
    PROFILE_ACCESSIBLE_FORWARD(get_accChildCount,(long* value),(value))
    PROFILE_ACCESSIBLE_FORWARD(get_accChild,(VARIANT child,IDispatch** value),(child,value))
    PROFILE_ACCESSIBLE_FORWARD(get_accDescription,(VARIANT child,BSTR* value),(child,value))
    PROFILE_ACCESSIBLE_FORWARD(get_accHelp,(VARIANT child,BSTR* value),(child,value))
    PROFILE_ACCESSIBLE_FORWARD(get_accHelpTopic,(BSTR* file,VARIANT child,long* topic),(file,child,topic))
    PROFILE_ACCESSIBLE_FORWARD(get_accFocus,(VARIANT* value),(value))
    PROFILE_ACCESSIBLE_FORWARD(get_accSelection,(VARIANT* value),(value))
    PROFILE_ACCESSIBLE_FORWARD(accSelect,(long flags,VARIANT child),(flags,child))
    PROFILE_ACCESSIBLE_FORWARD(accLocation,(long* x,long* y,long* width,long* height,VARIANT child),(x,y,width,height,child))
    PROFILE_ACCESSIBLE_FORWARD(accNavigate,(long direction,VARIANT start,VARIANT* end),(direction,start,end))
    PROFILE_ACCESSIBLE_FORWARD(accHitTest,(long x,long y,VARIANT* child),(x,y,child))
    PROFILE_ACCESSIBLE_FORWARD(put_accName,(VARIANT child,BSTR value),(child,value))
    PROFILE_ACCESSIBLE_FORWARD(put_accValue,(VARIANT child,BSTR value),(child,value))
#undef PROFILE_ACCESSIBLE_FORWARD
    HRESULT STDMETHODCALLTYPE get_accName(VARIANT child,BSTR* value) override {
        if(!self(child)) return standard_->get_accName(child,value);
        if(role_==ROLE_SYSTEM_COMBOBOX) return string(value,L"Saved profile");
        wchar_t name[256]{}; GetWindowTextW(hwnd_,name,256); return string(value,name);
    }
    HRESULT STDMETHODCALLTYPE get_accValue(VARIANT child,BSTR* value) override {
        if(!self(child)) return standard_->get_accValue(child,value);
        wchar_t name[256]{}; GetWindowTextW(hwnd_,name,256); return string(value,name);
    }
    HRESULT STDMETHODCALLTYPE get_accRole(VARIANT child,VARIANT* value) override {
        if(!self(child)) return standard_->get_accRole(child,value);
        if(!value) return E_POINTER; VariantInit(value); value->vt=VT_I4; value->lVal=role_; return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accState(VARIANT child,VARIANT* value) override {
        if(!self(child)) return standard_->get_accState(child,value);
        if(!value) return E_POINTER; VariantInit(value); value->vt=VT_I4;
        value->lVal=STATE_SYSTEM_FOCUSABLE;
        if(role_==ROLE_SYSTEM_COMBOBOX) value->lVal|=STATE_SYSTEM_HASPOPUP|(profilePopupKind==ProfilePopupKind::Selector ? STATE_SYSTEM_EXPANDED : STATE_SYSTEM_COLLAPSED);
        if(role_==ROLE_SYSTEM_CHECKBUTTON && profile().modeEnabled && GetDlgCtrlID(hwnd_)-85==profile().mode) value->lVal|=STATE_SYSTEM_CHECKED;
        if(!IsWindowEnabled(hwnd_)) value->lVal|=STATE_SYSTEM_UNAVAILABLE;
        if(GetFocus()==hwnd_ && profileAppActive) value->lVal|=STATE_SYSTEM_FOCUSED;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accKeyboardShortcut(VARIANT child,BSTR* value) override {
        return self(child) ? string(value,role_==ROLE_SYSTEM_COMBOBOX ? L"Alt+P" : L"") : standard_->get_accKeyboardShortcut(child,value);
    }
    HRESULT STDMETHODCALLTYPE get_accDefaultAction(VARIANT child,BSTR* value) override {
        return self(child) ? string(value,role_==ROLE_SYSTEM_COMBOBOX ? L"Open profiles" : role_==ROLE_SYSTEM_CHECKBUTTON ? L"Toggle" : L"Press") : standard_->get_accDefaultAction(child,value);
    }
    HRESULT STDMETHODCALLTYPE accDoDefaultAction(VARIANT child) override {
        if(!self(child)) return standard_->accDoDefaultAction(child);
        if(!IsWindow(hwnd_)) return CO_E_OBJNOTCONNECTED;
        return IsWindowEnabled(hwnd_) && PostMessageW(hwnd_,activate_,0,0) ? S_OK : S_FALSE;
    }
};
