// Document modified at : Thursday, July 10, 2014 3:22:02 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#pragma once
//////////////////////////////////////////////////
// CEMemDC - memory DC
//
// Author: Keith Rule
// Email:  keithr@europa.com
// Copyright 1996-1997, Keith Rule
//
// You may freely use or modify this code provided this
// Copyright is included in all derived versions.
//
// History - 10/3/97 Fixed scrolling bug.
//                   Added print support.
//           25 feb 98 - fixed minor assertion bug
//
// This class implements a memory Device Context

class CEMemDC : public CDC
{
public:
    
    // constructor sets up the memory DC
    CEMemDC( CDC* pDC ) : CDC()
    {
        ASSERT( pDC != NULL );
        
        m_pDC = pDC;
        m_pOldBitmap = NULL;
        m_boolMemDC = !pDC->IsPrinting();
        
        if ( m_boolMemDC )    // Create a Memory DC
        {
            pDC->GetClipBox( &m_rect );
            CreateCompatibleDC( pDC );
            m_boolitmap.CreateCompatibleBitmap( pDC, m_rect.Width(), m_rect.Height());
            m_pOldBitmap = SelectObject( &m_boolitmap );
            SetWindowOrg( m_rect.left, m_rect.top );
        }
        else        // Make a copy of the relevent parts of the current DC for printing
        {
            m_bPrinting = pDC->m_bPrinting;
            m_hDC       = pDC->m_hDC;
            m_hAttribDC = pDC->m_hAttribDC;
        }
    }
    
    // Destructor copies the contents of the mem DC to the original DC
    ~CEMemDC()
    {
        if ( m_boolMemDC ) 
        {    
            // Copy the offscreen bitmap onto the screen.
            m_pDC->BitBlt( m_rect.left, m_rect.top, m_rect.Width(), m_rect.Height(), this, m_rect.left, m_rect.top, SRCCOPY );
            //Swap back the original bitmap.
            SelectObject( m_pOldBitmap );
        } else 
		{
            // All we need to do is replace the DC with an illegal value,
            // this keeps us from accidently deleting the handles associated with
            // the CDC that was passed to the constructor.
            m_hDC = m_hAttribDC = NULL;
        }
    }
    
    // Allow usage as a pointer
    CEMemDC* operator->()
	{
		return this;
	}
    // Allow usage as a pointer
    operator CEMemDC*()
	{
		return this;
	}
    
private:
    CBitmap  m_boolitmap;      // Offscreen bitmap
    CBitmap* m_pOldBitmap;  // bitmap originally found in CEMemDC
    CDC*     m_pDC;         // Saves CDC passed in constructor
    CRect    m_rect;        // Rectangle of drawing area.
    BOOL     m_boolMemDC;      // TRUE if CDC really is a Memory DC.
};
