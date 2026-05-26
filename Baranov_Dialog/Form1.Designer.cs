namespace Baranov_Dialog
{
    partial class Form1
    {
        private System.ComponentModel.IContainer components = null;

        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        private void InitializeComponent()
        {
            textMessage = new TextBox();
            SendButton = new Button();
            comboRecipient = new ComboBox();
            label2 = new Label();
            btnConnect = new Button();
            btnDisconnect = new Button();
            chatHistoryBox = new TextBox();
            SuspendLayout();
            // 
            // textMessage
            // 
            textMessage.Location = new Point(341, 122);
            textMessage.Multiline = true;
            textMessage.Name = "textMessage";
            textMessage.PlaceholderText = "Введите сообщение...";
            textMessage.Size = new Size(348, 56);
            textMessage.TabIndex = 5;
            // 
            // SendButton
            // 
            SendButton.Location = new Point(341, 194);
            SendButton.Name = "SendButton";
            SendButton.Size = new Size(211, 50);
            SendButton.TabIndex = 6;
            SendButton.Text = "Send";
            SendButton.UseVisualStyleBackColor = true;
            SendButton.Click += SendButton_Click;
            // 
            // comboRecipient
            // 
            comboRecipient.DropDownStyle = ComboBoxStyle.DropDownList;
            comboRecipient.FormattingEnabled = true;
            comboRecipient.Location = new Point(568, 221);
            comboRecipient.Name = "comboRecipient";
            comboRecipient.Size = new Size(121, 23);
            comboRecipient.TabIndex = 7;
            // 
            // label2
            // 
            label2.AutoSize = true;
            label2.Font = new Font("Segoe UI", 12F);
            label2.Location = new Point(568, 194);
            label2.Name = "label2";
            label2.Size = new Size(97, 21);
            label2.TabIndex = 8;
            label2.Text = "Получатель:";
            // 
            // btnConnect
            // 
            btnConnect.Location = new Point(341, 66);
            btnConnect.Name = "btnConnect";
            btnConnect.Size = new Size(170, 50);
            btnConnect.TabIndex = 9;
            btnConnect.Text = "Connect";
            btnConnect.UseVisualStyleBackColor = true;
            btnConnect.Click += btnConnect_Click;
            // 
            // btnDisconnect
            // 
            btnDisconnect.Location = new Point(519, 66);
            btnDisconnect.Name = "btnDisconnect";
            btnDisconnect.Size = new Size(170, 50);
            btnDisconnect.TabIndex = 10;
            btnDisconnect.Text = "Disconnect";
            btnDisconnect.UseVisualStyleBackColor = true;
            // 
            // chatHistoryBox
            // 
            chatHistoryBox.Location = new Point(12, 12);
            chatHistoryBox.Multiline = true;
            chatHistoryBox.Name = "chatHistoryBox";
            chatHistoryBox.ReadOnly = true;
            chatHistoryBox.ScrollBars = ScrollBars.Vertical;
            chatHistoryBox.Size = new Size(279, 361);
            chatHistoryBox.TabIndex = 11;
            // 
            // Form1
            // 
            AutoScaleDimensions = new SizeF(7F, 15F);
            AutoScaleMode = AutoScaleMode.Font;
            ClientSize = new Size(785, 416);
            Controls.Add(chatHistoryBox);
            Controls.Add(btnDisconnect);
            Controls.Add(btnConnect);
            Controls.Add(label2);
            Controls.Add(comboRecipient);
            Controls.Add(SendButton);
            Controls.Add(textMessage);
            Name = "Form1";
            Text = "Баранов АС-23-04";
            FormClosing += Form1_FormClosing;
            ResumeLayout(false);
            PerformLayout();
        }

        #endregion
        private TextBox textMessage;
        private Button SendButton;
        private ComboBox comboRecipient;
        private Label label2;
        private Button btnConnect;
        private Button btnDisconnect;
        private TextBox chatHistoryBox;
    }
}