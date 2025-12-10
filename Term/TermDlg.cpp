// TermDlg.cpp : 구현 파일
#include "pch.h"
#include "framework.h"
#include "Term.h"
#include "TermDlg.h"
#include "afxdialogex.h"
#include <vector>
#include <set>
#include <locale.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// [수정 포인트] 파일명과 관계없이 이미지를 찾기 위한 헬퍼 함수
// 폴더 내의 첫 번째 jpg/png 파일을 찾아 반환
CString FindFirstImageFile(CString strFolderPath)
{
    CFileFind finder;
    CString strSearchPath;
    strSearchPath.Format(_T("%s\\*.*"), strFolderPath);

    BOOL bWorking = finder.FindFile(strSearchPath);
    while (bWorking)
    {
        bWorking = finder.FindNextFile();
        if (finder.IsDots() || finder.IsDirectory()) continue;

        CString strExt = finder.GetFilePath().Right(4);
        strExt.MakeLower();

        // jpg 또는 png 파일이면 바로 경로 반환
        if (strExt == _T(".jpg") || strExt == _T(".png")) {
            return finder.GetFilePath();
        }
    }
    return _T(""); // 못 찾음
}

CTermDlg::CTermDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_TERM_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    m_nCurrentChapter = 1;
    m_nSelectedIdx = -1;
}

void CTermDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    // 리스트 컨트롤 ID 확인 (리소스 편집기와 일치해야 함)
    DDX_Control(pDX, IDC_LIST_CONSTITUENT, m_listConstituent);
}

BEGIN_MESSAGE_MAP(CTermDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_LBUTTONDOWN()
    ON_BN_CLICKED(IDC_BTN_SEARCH_FOLDER, &CTermDlg::OnBnClickedBtnSearchFolder)
    ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_CHAPTER, &CTermDlg::OnDeltaposSpinChapter)
    ON_NOTIFY(NM_CLICK, IDC_LIST_CONSTITUENT, &CTermDlg::OnNMClickListConstituent)
END_MESSAGE_MAP()

BOOL CTermDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != nullptr)
    {
        BOOL bNameValid;
        CString strAboutMenu;
        bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    InitListControl();

    return TRUE;
}

void CTermDlg::InitListControl()
{
    // 리스트 스타일: 격자, 한 줄 전체 선택
    m_listConstituent.SetExtendedStyle(LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    m_listConstituent.InsertColumn(0, _T("장"), LVCFMT_CENTER, 40);
    m_listConstituent.InsertColumn(1, _T("행"), LVCFMT_CENTER, 40);
    m_listConstituent.InsertColumn(2, _T("번"), LVCFMT_CENTER, 40);
}

// [핵심 기능] 폴더 선택 및 CSV 로드
void CTermDlg::OnBnClickedBtnSearchFolder()
{
    // 폴더 선택 대화상자
    CFolderPickerDialog dlg(NULL, 0, this, 0);
    if (dlg.DoModal() != IDOK) return;

    m_strWorkDir = dlg.GetPathName();

    // 폴더명 추출 ("월인천강지곡 권상")
    int nPos = m_strWorkDir.ReverseFind('\\');
    CString strBookName = (nPos != -1) ? m_strWorkDir.Mid(nPos + 1) : m_strWorkDir;
    SetDlgItemText(IDC_EDIT_BOOK_NAME, strBookName);

    // CSV 파일 경로 생성
    CString csvPath;
    csvPath.Format(_T("%s\\typeDB.csv"), m_strWorkDir);

    // 파일 존재 여부 확인
    if (GetFileAttributes(csvPath) == INVALID_FILE_ATTRIBUTES) {
        AfxMessageBox(_T("선택한 폴더에 typeDB.csv 파일이 없습니다.\n경로를 확인해주세요."));
        return;
    }

    LoadCSV(csvPath);
}

void CTermDlg::LoadCSV(CString path)
{
    CWaitCursor wait; // 로딩 중 커서 변경
    m_vecData.clear();
    CStdioFile file;

    // 한글 경로 처리를 위해 로케일 설정 (필요시)
    setlocale(LC_ALL, "Korean");

    if (!file.Open(path, CFile::modeRead | CFile::typeText)) {
        AfxMessageBox(_T("CSV 파일을 열 수 없습니다."));
        return;
    }

    CString strLine, strVal;
    // 첫 줄(헤더) 읽어서 버림
    file.ReadString(strLine);

    while (file.ReadString(strLine))
    {
        if (strLine.IsEmpty()) continue;

        CharData data;
        // CSV 파싱: 콤마(,) 기준
        // [0]TypeID, [1]Group, [2]Ch, [3]sx, [4]sy, [5]Line, [6]Seq, [7]w, [8]h
        AfxExtractSubString(data.typeID, strLine, 0, ',');
        data.typeID.Trim(); data.typeID.Trim(_T('\"')); // 따옴표/공백 제거

        AfxExtractSubString(data.typeGroup, strLine, 1, ',');
        data.typeGroup.Trim();

        AfxExtractSubString(strVal, strLine, 2, ','); data.chapter = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 3, ','); data.sx = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 4, ','); data.sy = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 5, ','); data.line = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 6, ','); data.seq = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 7, ','); data.w = _ttoi(strVal);
        AfxExtractSubString(strVal, strLine, 8, ','); data.h = _ttoi(strVal);

        m_vecData.push_back(data);
    }
    file.Close();

    // 데이터가 없으면 종료
    if (m_vecData.empty()) {
        AfxMessageBox(_T("데이터를 읽어오지 못했습니다."));
        return;
    }

    // 통계 계산
    std::set<CString> setGroups, setTypeIDs;
    int nMaxChapter = 0;
    for (const auto& d : m_vecData) {
        setGroups.insert(d.typeGroup);
        setTypeIDs.insert(d.typeID);
        if (d.chapter > nMaxChapter) nMaxChapter = d.chapter;
    }

    // 통계 UI 업데이트
    SetDlgItemInt(IDC_STATIC_TOTAL_CHAR_COUNT, (int)m_vecData.size());
    SetDlgItemInt(IDC_STATIC_TOTAL_CHAR_TYPE, (int)setTypeIDs.size());

    CSpinButtonCtrl* pSpin = (CSpinButtonCtrl*)GetDlgItem(IDC_SPIN_CHAPTER);
    if (pSpin) {
        pSpin->SetRange(1, nMaxChapter);
        pSpin->SetPos(1);
    }

    // 1장 이미지 로드
    LoadChapterImage(1);
}

// [핵심 기능] 01_scan 폴더에서 스캔 이미지 로드
void CTermDlg::LoadChapterImage(int nChapter)
{
    if (!m_imgMain.IsNull()) m_imgMain.Destroy();

    m_nCurrentChapter = nChapter;
    CString path;
    HRESULT hr = E_FAIL;

    // 경로 생성 시도: 01_scan/001.jpg, 001.png, 1.jpg, 1.png 순서
    const TCHAR* formats[] = { _T("%03d.jpg"), _T("%03d.png"), _T("%d.jpg"), _T("%d.png") };

    for (int i = 0; i < 4; i++) {
        CString fileName;
        fileName.Format(formats[i], nChapter);
        // [경로 주의] m_strWorkDir\\01_scan\\파일명
        path.Format(_T("%s\\01_scan\\%s"), m_strWorkDir, fileName);

        hr = m_imgMain.Load(path);
        if (SUCCEEDED(hr)) break;
    }

    m_nSelectedIdx = -1;

    if (SUCCEEDED(hr)) {
        // 해당 장의 첫 번째 글자 자동 선택
        for (size_t i = 0; i < m_vecData.size(); i++) {
            if (m_vecData[i].chapter == nChapter) {
                m_nSelectedIdx = (int)i;
                break;
            }
        }
    }
    else {
        // 이미지 로드 실패 시 흰 화면 유지
        Invalidate();
        return;
    }

    // 선택 정보 갱신
    if (m_nSelectedIdx != -1) UpdateTypeInfo(m_nSelectedIdx);

    // 장 정보 갱신
    int nChCount = 0;
    for (const auto& d : m_vecData) if (d.chapter == nChapter) nChCount++;
    SetDlgItemInt(IDC_STATIC_CHAPTER_COUNT, nChCount);
    SetDlgItemInt(IDC_EDIT_CHAPTER_NUM, nChapter);

    Invalidate();
}

void CTermDlg::OnPaint()
{
    if (IsIconic()) {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    }
    else {
        CPaintDC dc(this);

        // 메인 이미지 뷰 영역
        CWnd* pWnd = GetDlgItem(IDC_STATIC_MAIN_VIEW);
        if (!pWnd || m_imgMain.IsNull()) return;

        CRect rectView;
        pWnd->GetWindowRect(&rectView);
        ScreenToClient(&rectView);

        // 이미지 그리기
        dc.SetStretchBltMode(HALFTONE);
        m_imgMain.Draw(dc.m_hDC, rectView);

        double scaleX = (double)rectView.Width() / m_imgMain.GetWidth();
        double scaleY = (double)rectView.Height() / m_imgMain.GetHeight();

        CGdiObject* pOldBrush = dc.SelectStockObject(NULL_BRUSH);

        // 박스 그리기
        for (size_t i = 0; i < m_vecData.size(); i++)
        {
            if (m_vecData[i].chapter != m_nCurrentChapter) continue;

            CRect rcChar;
            rcChar.left = rectView.left + (int)(m_vecData[i].sx * scaleX);
            rcChar.top = rectView.top + (int)(m_vecData[i].sy * scaleY);
            rcChar.right = rcChar.left + (int)(m_vecData[i].w * scaleX);
            rcChar.bottom = rcChar.top + (int)(m_vecData[i].h * scaleY);

            CPen pen;
            if ((int)i == m_nSelectedIdx) pen.CreatePen(PS_SOLID, 2, RGB(255, 0, 0)); // 빨강 (선택)
            else pen.CreatePen(PS_SOLID, 1, RGB(0, 255, 0)); // 초록 (일반)

            CPen* pOldPen = dc.SelectObject(&pen);
            dc.Rectangle(rcChar);
            dc.SelectObject(pOldPen);
        }
        dc.SelectObject(pOldBrush);
    }
}

void CTermDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    CWnd* pWnd = GetDlgItem(IDC_STATIC_MAIN_VIEW);
    if (!pWnd || m_imgMain.IsNull()) {
        CDialogEx::OnLButtonDown(nFlags, point);
        return;
    }

    CRect rectView;
    pWnd->GetWindowRect(&rectView);
    ScreenToClient(&rectView);

    if (rectView.PtInRect(point))
    {
        double scaleX = (double)m_imgMain.GetWidth() / rectView.Width();
        double scaleY = (double)m_imgMain.GetHeight() / rectView.Height();

        int imgX = (int)((point.x - rectView.left) * scaleX);
        int imgY = (int)((point.y - rectView.top) * scaleY);

        for (size_t i = 0; i < m_vecData.size(); i++)
        {
            if (m_vecData[i].chapter != m_nCurrentChapter) continue;

            CRect rcOrg(m_vecData[i].sx, m_vecData[i].sy,
                m_vecData[i].sx + m_vecData[i].w, m_vecData[i].sy + m_vecData[i].h);

            if (rcOrg.PtInRect(CPoint(imgX, imgY)))
            {
                m_nSelectedIdx = (int)i;
                UpdateTypeInfo(m_nSelectedIdx);
                Invalidate();
                break;
            }
        }
    }
    CDialogEx::OnLButtonDown(nFlags, point);
}

// [핵심 수정] 03_type 폴더 내의 이미지 찾기 (파일명 무관)
void CTermDlg::ShowCharImage(CString typeID, int nCtrlID)
{
    CWnd* pWnd = GetDlgItem(nCtrlID);
    if (!pWnd) return;

    CClientDC dc(pWnd);
    CRect rect;
    pWnd->GetClientRect(&rect);
    dc.FillSolidRect(rect, RGB(255, 255, 255)); // 흰색 초기화

    // 1. [TypeID] 폴더 경로 생성
    // 경로 예: ...\월인천강지곡 권상\03_type\114C116F
    CString strTypeFolder;
    strTypeFolder.Format(_T("%s\\03_type\\%s"), m_strWorkDir, typeID);

    // 2. 해당 폴더 내의 이미지 파일(jpg, png) 찾기
    CString strImagePath = FindFirstImageFile(strTypeFolder);

    // 3. 폴더가 없다면? (TypeID 자체가 파일명인 경우 대비)
    if (strImagePath.IsEmpty()) {
        // 03_type\TypeID.jpg 형식인지 체크
        CString fallbackPath;
        fallbackPath.Format(_T("%s\\03_type\\%s.jpg"), m_strWorkDir, typeID);
        if (GetFileAttributes(fallbackPath) != INVALID_FILE_ATTRIBUTES) strImagePath = fallbackPath;
        else {
            fallbackPath.Format(_T("%s\\03_type\\%s.png"), m_strWorkDir, typeID);
            if (GetFileAttributes(fallbackPath) != INVALID_FILE_ATTRIBUTES) strImagePath = fallbackPath;
        }
    }

    // 4. 이미지 그리기
    if (!strImagePath.IsEmpty())
    {
        CImage img;
        if (SUCCEEDED(img.Load(strImagePath))) {
            img.Draw(dc.m_hDC, rect); // Picture Control에 꽉 채워 그리기
        }
    }
}

void CTermDlg::UpdateTypeInfo(int nIdx)
{
    if (nIdx < 0 || nIdx >= m_vecData.size()) return;
    const auto& d = m_vecData[nIdx];

    // 이미지 표시 (수정된 로직 사용)
    ShowCharImage(d.typeID, IDC_STATIC_CHAR_IMG);
    ShowCharImage(d.typeID, IDC_STATIC_SELECTED_IMG);

    SetDlgItemText(IDC_STATIC_UNICODE_TEXT, d.typeID);

    CString strPos;
    strPos.Format(_T("%d장 %d행 %d번"), d.chapter, d.line, d.seq);
    SetDlgItemText(IDC_STATIC_POS_TEXT, strPos);

    UpdateConstituentList(nIdx);
}

void CTermDlg::UpdateConstituentList(int nIdx)
{
    m_listConstituent.DeleteAllItems();
    if (nIdx < 0) return;

    CString targetGroup = m_vecData[nIdx].typeGroup;
    int nItem = 0;
    int nSelectRow = -1;

    for (size_t i = 0; i < m_vecData.size(); i++)
    {
        if (m_vecData[i].typeGroup == targetGroup)
        {
            CString strTemp;
            strTemp.Format(_T("%d"), m_vecData[i].chapter);
            m_listConstituent.InsertItem(nItem, strTemp);

            strTemp.Format(_T("%d"), m_vecData[i].line);
            m_listConstituent.SetItemText(nItem, 1, strTemp);

            strTemp.Format(_T("%d"), m_vecData[i].seq);
            m_listConstituent.SetItemText(nItem, 2, strTemp);

            m_listConstituent.SetItemData(nItem, (DWORD_PTR)i);

            if ((int)i == nIdx) nSelectRow = nItem;
            nItem++;
        }
    }

    if (nSelectRow != -1) {
        m_listConstituent.SetItemState(nSelectRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_listConstituent.EnsureVisible(nSelectRow, FALSE);
    }
}

void CTermDlg::OnNMClickListConstituent(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    int nItem = pNMItemActivate->iItem;

    if (nItem != -1)
    {
        int nDataIdx = (int)m_listConstituent.GetItemData(nItem);
        if (nDataIdx >= 0 && nDataIdx < m_vecData.size())
        {
            if (m_vecData[nDataIdx].chapter != m_nCurrentChapter) {
                LoadChapterImage(m_vecData[nDataIdx].chapter);
            }
            m_nSelectedIdx = nDataIdx;
            UpdateTypeInfo(m_nSelectedIdx);
            Invalidate();
        }
    }
    *pResult = 0;
}

void CTermDlg::OnDeltaposSpinChapter(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
    int nNextPage = pNMUpDown->iPos + pNMUpDown->iDelta;
    if (nNextPage >= 1) LoadChapterImage(nNextPage);
    *pResult = 0;
}

void CTermDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX) {}
    else CDialogEx::OnSysCommand(nID, lParam);
}

HCURSOR CTermDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}