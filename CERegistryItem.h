// Document modified at : Thursday, October 03, 2002 01:23:57 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CERegistryItem.h: interface for the CERegistryItem class.

class CERegistryItem
{
public:
  CERegistryItem();
  virtual ~CERegistryItem();

  LPCTSTR GetName()
  {
    return m_csName;
  };
  void SetName( LPCTSTR lp_strName )
  {
    m_csName = lp_strName;
  };

protected:

  CString m_csName;

};
