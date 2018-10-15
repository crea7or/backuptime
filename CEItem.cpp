// Document modified at : Tuesday, September 17, 2002 08:19:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEItem.cpp: implementation of the CEItem class.
#include "stdafx.h"
#include "CEItem.h"
#include "CEItemFolder.h"
#include "CEItemRoot.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEItem::CEItem( CEItemFolder* lp_ceParentItemFolder )
{
  m_dwordAttributes = 0;
  SetParentFolder( lp_ceParentItemFolder );
  m_enType = TYPE_ITEM_NULL;
}

CEItem::~CEItem()
{}

void CEItem::SetFindData( WIN32_FIND_DATA* lp_stFindFileData )
{
  SetName( lp_stFindFileData->cFileName );
  SetAttributes( lp_stFindFileData->dwFileAttributes );
  SetLastWriteTime( lp_stFindFileData->ftLastWriteTime );
  SetSize( CEHelper::MakeDword64( lp_stFindFileData->nFileSizeLow, lp_stFindFileData->nFileSizeHigh ));
}

void CEItem::GetPath( LPSTRING lp_csString )
{
  if ( GetParentFolder() != NULL )
  {
    GetParentFolder()->GetPath( lp_csString );
  }
  CEHelper::CompleteSlash( lp_csString );
  *lp_csString += GetName();
}

void CEItem::GetPathByRoot( LPSTRING lp_csString, CEItemRoot* lp_ceItemRoot )
{
  if ( GetParentFolder() != NULL )
  {
    GetParentFolder()->GetPathByRoot( lp_csString, lp_ceItemRoot );
    CEHelper::CompleteSlash( lp_csString );
    *lp_csString += GetName();
  }
  else
  {
    CEHelper::CompleteSlash( lp_csString );
    *lp_csString += lp_ceItemRoot->GetName();
  }
}

void CEItem::GetRelativePath( LPSTRING lp_csString )
{
  if ( GetParentFolder() != NULL )
  {
    GetParentFolder()->GetRelativePath( lp_csString );
    CEHelper::CompleteSlash( lp_csString );
    *lp_csString += GetName();
  }
}

BOOL CEItem::IsAccessible()
{
  BOOL l_boolResult = FALSE;

  CString l_csItemName;
  GetPath( &l_csItemName );

  m_dwordAttributes = GetFileAttributes( l_csItemName );

  if ( m_dwordAttributes != INVALID_FILE_ATTRIBUTES )
  {
    l_boolResult = TRUE;
  }

  return l_boolResult;
}