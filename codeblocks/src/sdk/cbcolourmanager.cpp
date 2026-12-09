/*
 * This file is part of the Code::Blocks IDE and licensed under the GNU Lesser General Public License, version 3
 * http://www.gnu.org/licenses/lgpl-3.0.html
 *
 * $Revision: 12141 $
 * $Id: cbcolourmanager.cpp 12141 2020-05-31 15:54:38Z fuscated $
 * $HeadURL: https://svn.code.sf.net/p/codeblocks/code/branches/release-25.03/src/sdk/cbcolourmanager.cpp $
 */

#include "sdk_precomp.h"

#ifndef CB_PRECOMP
    #include "configmanager.h"
#endif // CB_PRECOMP

#include "cbcolourmanager.h"

template<> ColourManager* Mgr<ColourManager>::instance = nullptr;
template<> bool  Mgr<ColourManager>::isShutdown = false;

void ColourManager::Load()
{
    ConfigManager *config = Manager::Get()->GetConfigManager(wxT("colours"));
    const wxArrayString &colours = config->EnumerateKeys(wxT("list"));
    for (size_t ii = 0; ii < colours.GetCount(); ++ii)
    {
        const wxString &id = colours[ii].Lower();
        const wxColour &colour = config->ReadColour(wxT("list/") + id);

        ColourDefMap::iterator it = m_colours.find(id);
        if (it != m_colours.end())
            it->second.value = colour;
        else
        {
            ColourDef def;
            def.value = def.defaultValue = def.stockDefaultValue = colour;
            m_colours[id] = def;
        }
    }
}

void ColourManager::Save()
{
    ConfigManager *config = Manager::Get()->GetConfigManager(wxT("colours"));
    for (ColourDefMap::const_iterator it = m_colours.begin(); it != m_colours.end(); ++it)
    {
        if (it->second.value != it->second.defaultValue)
            config->Write(wxT("list/") + it->first, it->second.value);
        else
            config->UnSet(wxT("list/") + it->first);
    }
}

void ColourManager::RegisterColour(const wxString &category, const wxString &name,
                                   const wxString &id, const wxColour &defaultColour)
{
    wxString lowerID =  id.Lower();
    ColourDefMap::iterator it = m_colours.find(lowerID);
    if (it != m_colours.end())
    {
        it->second.name = name;
        it->second.category = category;
        it->second.defaultValue = defaultColour;
        it->second.stockDefaultValue = defaultColour;
    }
    else
    {
        ColourDef def;
        def.name = name;
        def.category = category;
        def.value = def.defaultValue = def.stockDefaultValue = defaultColour;
        m_colours[lowerID] = def;
    }
}

void ColourManager::SetDefaultColour(const wxString &id, const wxColour &defaultColour)
{
    const wxString lowerID = id.Lower();
    ColourDefMap::iterator it = m_colours.find(lowerID);
    if (it == m_colours.end())
        return;

    const bool wasDefault = (it->second.value == it->second.defaultValue);
    it->second.defaultValue = defaultColour;
    if (wasDefault)
    {
        ConfigManager *config = Manager::Get()->GetConfigManager(wxT("colours"));
        if (!config || !config->Exists(wxT("list/") + lowerID))
            it->second.value = defaultColour;
    }
}

void ColourManager::ResetDefaultColour(const wxString &id)
{
    const wxString lowerID = id.Lower();
    ColourDefMap::iterator it = m_colours.find(lowerID);
    if (it == m_colours.end())
        return;

    const wxColour stock = it->second.stockDefaultValue.IsOk()
                               ? it->second.stockDefaultValue
                               : it->second.defaultValue;
    SetDefaultColour(lowerID, stock);
}

wxColour ColourManager::GetColour(const wxString &id) const
{
    ColourDefMap::const_iterator it = m_colours.find(id.Lower());
    return it != m_colours.end() ? it->second.value : *wxBLACK;
}

wxColour ColourManager::GetDefaultColour(const wxString &id) const
{
    ColourDefMap::const_iterator it = m_colours.find(id.Lower());
    return it != m_colours.end() ? it->second.defaultValue : *wxBLACK;
}

void ColourManager::SetColour(const wxString &id, const wxColour &colour)
{
    ColourDefMap::iterator it = m_colours.find(id.Lower());
    if (it != m_colours.end())
        it->second.value = colour;
}

const ColourManager::ColourDefMap& ColourManager::GetColourDefinitions() const
{
    return m_colours;
}
