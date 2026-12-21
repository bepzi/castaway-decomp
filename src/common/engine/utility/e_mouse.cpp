struct EMouseEvent;

class EMouse
{
public:
    virtual void LoadMouse();
    virtual void UnloadMouse();
    virtual void UpdateMouse();
    virtual bool IsMousePresent();
    virtual int GetMouseDPI();
    virtual int GetButtons();
    virtual int GetX();
    virtual int GetY();
    virtual int GetW();
    virtual bool ReadMouseEvent(EMouseEvent*);
};

void EMouse::LoadMouse() {}

void EMouse::UnloadMouse() {}

void EMouse::UpdateMouse() {}

bool EMouse::IsMousePresent() { return false; }

int EMouse::GetMouseDPI() { return 72; }

int EMouse::GetButtons() { return 0; }

int EMouse::GetX() { return 0; }

int EMouse::GetY() { return 0; }

int EMouse::GetW() { return 0; }

bool EMouse::ReadMouseEvent(EMouseEvent*) { return false; }
