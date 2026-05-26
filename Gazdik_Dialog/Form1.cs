using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows.Forms;

namespace Gazdik_Dialog
{
    public partial class Form1 : Form
    {
        [DllImport("Gazdik_DLLTCP.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void SendMessageFromSharp(Gazdik_InteropMessage msg);

        [DllImport("Gazdik_DLLTCP.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern bool ReceiveMessageFromSharp(ref Gazdik_InteropMessage msg);

        [DllImport("Gazdik_DLLTCP.dll", CallingConvention = CallingConvention.Cdecl)]
        public static extern void CloseClientNode();

        private Gazdik_InteropMessage currentMsg = new Gazdik_InteropMessage();
        private Thread listenerThread;
        private bool isConnected = false;
        private SynchronizationContext uiContext;
        private System.Windows.Forms.Timer pingTimer;

        public Form1()
        {
            InitializeComponent();
            btnDisconnect.Click += btnDisconnect_Click;
            uiContext = SynchronizationContext.Current;

            pingTimer = new System.Windows.Forms.Timer();
            pingTimer.Interval = 10000;
            pingTimer.Tick += PingTimer_Tick;

            UpdateUIState();
            chatHistoryBox.Text = "Готов к подключению...\r\n";
            this.Text = "Газдик АС-23-04 (Не в сети)";
        }

        private void PingTimer_Tick(object sender, EventArgs e)
        {
            if (isConnected)
            {
                SendMessageFromSharp(MsgFactory.infoMsg);
            }
        }

        private void NetworkListener()
        {
            SendMessageFromSharp(MsgFactory.connectMsg);

            while (ReceiveMessageFromSharp(ref currentMsg))
            {
                if (!isConnected)
                {
                    isConnected = true;
                    uiContext.Post(_ => {
                        UpdateUIState();
                        pingTimer.Start();
                    }, null);
                }
                ProcessIncomingMessage(currentMsg);
            }

            isConnected = false;
            uiContext.Post(_ => HandleDisconnection(), null);
        }

        private void ProcessIncomingMessage(Gazdik_InteropMessage msg)
        {
            uiContext.Post(_ =>
            {
                string expectedTitle = $"Газдик АС-23-04 (Клиент {msg.to})";
                if (this.Text != expectedTitle)
                {
                    if (this.Text.Contains("Не в сети"))
                        chatHistoryBox.AppendText($"Подключен клиент {msg.to}\r\n");

                    this.Text = expectedTitle;
                }

                switch (msg.msgType)
                {
                    case Gazdik_Cmd.CMD_INFO:
                        List<string> ids = msg.data.Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries).ToList();
                        RefreshComboBox(ids);
                        break;

                    case Gazdik_Cmd.CMD_DATA:
                        chatHistoryBox.AppendText(msg.data + "\r\n");
                        break;
                }
            }, null);
        }

        private void HandleDisconnection()
        {
            pingTimer.Stop();
            comboRecipient.Items.Clear();
            UpdateUIState();
            chatHistoryBox.AppendText("Отключен от сервера.\r\n");
            this.Text = "Газдик АС-23-04 (Не в сети)";
        }

        private void UpdateUIState()
        {
            btnConnect.Enabled = !isConnected;
            btnDisconnect.Enabled = isConnected;
            SendButton.Enabled = isConnected;
            comboRecipient.Enabled = isConnected;
            textMessage.Enabled = isConnected;
        }

        private void RefreshComboBox(List<string> ids)
        {
            string selectedText = comboRecipient.SelectedIndex >= 0 ? comboRecipient.Text : "";
            comboRecipient.Items.Clear();

            if (ids.Count == 0) return;

            comboRecipient.Items.Add("Все клиенты");
            comboRecipient.Items.AddRange(ids.Select(id => $"Клиент {id}").ToArray());

            int newIndex = comboRecipient.Items.IndexOf(selectedText);
            comboRecipient.SelectedIndex = newIndex >= 0 ? newIndex : 0;
        }

        private void btnConnect_Click(object sender, EventArgs e)
        {
            if (isConnected) return;
            listenerThread = new Thread(NetworkListener) { IsBackground = true };
            listenerThread.Start();
        }

        private void btnDisconnect_Click(object sender, EventArgs e)
        {
            DisconnectClient();
        }

        private void SendButton_Click(object sender, EventArgs e)
        {
            if (!isConnected || comboRecipient.SelectedIndex < 0) return;

            int targetIndex = Gazdik_Target.BROADCAST;
            if (comboRecipient.SelectedIndex > 0)
            {
                string textId = comboRecipient.Text.Replace("Клиент ", "");
                if (!int.TryParse(textId, out targetIndex)) return;
            }

            string textMsg = textMessage.Text;
            if (string.IsNullOrWhiteSpace(textMsg)) return;

            Gazdik_InteropMessage dataMsg = new Gazdik_InteropMessage
            {
                to = targetIndex,
                msgType = Gazdik_Cmd.CMD_DATA,
                data = textMsg
            };

            SendMessageFromSharp(dataMsg);
            textMessage.Clear();
        }

        private void comboRecipient_DropDown(object sender, EventArgs e)
        {
            if (isConnected)
            {
                SendMessageFromSharp(MsgFactory.infoMsg);
            }
        }

        private void Form1_FormClosing(object sender, FormClosingEventArgs e)
        {
            DisconnectClient();
        }

        private void DisconnectClient()
        {
            if (isConnected)
            {
                SendMessageFromSharp(MsgFactory.disconnectMsg);
                CloseClientNode();
            }
        }
    }

    public static class Gazdik_Target
    {
        public const int BROADCAST = -1;
        public const int SERVER = -2;
    }

    public enum Gazdik_Cmd : int
    {
        CMD_CONNECT = 0,
        CMD_DISCONNECT = 1,
        CMD_INFO = 2,
        CMD_DATA = 3,
        CMD_CLOSE = 4
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    public struct Gazdik_InteropMessage
    {
        public int to;
        public Gazdik_Cmd msgType;

        [MarshalAs(UnmanagedType.LPWStr)]
        public String data;
    }

    public static class MsgFactory
    {
        public static Gazdik_InteropMessage connectMsg = new Gazdik_InteropMessage { to = Gazdik_Target.SERVER, msgType = Gazdik_Cmd.CMD_CONNECT, data = "" };
        public static Gazdik_InteropMessage disconnectMsg = new Gazdik_InteropMessage { to = Gazdik_Target.SERVER, msgType = Gazdik_Cmd.CMD_DISCONNECT, data = "" };
        public static Gazdik_InteropMessage infoMsg = new Gazdik_InteropMessage { to = Gazdik_Target.SERVER, msgType = Gazdik_Cmd.CMD_INFO, data = "" };
    }
}