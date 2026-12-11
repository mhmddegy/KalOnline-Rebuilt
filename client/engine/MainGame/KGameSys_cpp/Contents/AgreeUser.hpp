
void View_Not_Agree_User::OnOK()
{
    Close();
    // 게임 종료
    KWindowCollector::GameExit(10);
}