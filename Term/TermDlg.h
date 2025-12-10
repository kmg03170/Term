#pragma once
#include <vector>
#include <set>

// 데이터 구조체 (CSV 파싱용)
struct CharData {
    CString typeID;     // 글자 식별 ID (예: 114C...)
    CString typeGroup;  // 그룹 ID
    int chapter;        // 장
    int sx, sy, w, h;   // 좌표 및 크기
    int line, seq;      // 행, 번
};

class CTermDlg : public CDialogEx
{
public:
    CTermDlg(CWnd* pParent = nullptr);

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_TERM_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

protected:
    HICON m_hIcon;

    // [멤버 변수]
    CString m_strWorkDir;       // 선택한 책 폴더 경로
    std::vector<CharData> m_vecData; // 전체 데이터 저장
    CImage m_imgMain;           // 현재 메인 이미지 (스캔본)

    int m_nCurrentChapter;      // 현재 보고 있는 장 번호
    int m_nSelectedIdx;         // 현재 선택된 데이터 인덱스 (vector 기준)

    // [컨트롤 변수]
    CListCtrl m_listConstituent; // 구성 글자 리스트

    // [내부 함수]
    void InitListControl();
    void LoadCSV(CString path);
    void LoadChapterImage(int nChapter);
    void ShowCharImage(CString typeID, int nCtrlID); // 작은 이미지 표시
    void UpdateTypeInfo(int nIdx);      // 우측 정보 갱신
    void UpdateConstituentList(int nIdx); // 리스트 갱신
    void DrawMainImage(); // OnPaint에서 호출

    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnBnClickedBtnSearchFolder(); // 폴더 찾기 버튼
    afx_msg void OnDeltaposSpinChapter(NMHDR* pNMHDR, LRESULT* pResult); // 장 번호 스핀
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point); // 메인 이미지 클릭
    afx_msg void OnNMClickListConstituent(NMHDR* pNMHDR, LRESULT* pResult); // 리스트 클릭

    DECLARE_MESSAGE_MAP()
};