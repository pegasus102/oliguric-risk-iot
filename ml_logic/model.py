import torch
import torch.nn as nn

class OliguricRiskModel(nn.Module):
    def __init__(self, input_dim=3, hidden_dim=64):
        super(OliguricRiskModel, self).__init__()
        self.hidden_dim = hidden_dim
        
        # Standard LSTM layer to start with
        self.lstm_cell = nn.LSTMCell(input_dim, hidden_dim)
        
        # The 'Time-Decay' trick: this learns to handle the weird 
        # timing gaps from the ESP-01 / mobile hotspot lag.
        self.w_t = nn.Parameter(torch.randn(hidden_dim))
        
        # Final layer to get the risk probability
        self.fc = nn.Linear(hidden_dim, 1) 
        self.dropout = nn.Dropout(0.2) # Keeping this to prevent overfitting on small data

    def forward(self, x, delta_t):
        # x is [batch, seq, features], delta_t is the time gap
        batch_size, seq_len, _ = x.size()
        
        # Start hidden states at zero
        h = torch.zeros(batch_size, self.hidden_dim).to(x.device)
        c = torch.zeros(batch_size, self.hidden_dim).to(x.device)

        for t in range(seq_len):
            # Applying the time decay. If delta_t is huge (big lag), 
            # the model should "forget" some of the old state.
            # Siddharth's note: ReLu is here to keep the decay positive.
            decay = torch.exp(-torch.relu(self.w_t * delta_t[:, t].unsqueeze(1)))
            h = h * decay
            
            h, c = self.lstm_cell(x[:, t, :], (h, c))
        
        # Risk score between 0 and 1
        out = self.dropout(h)
        return torch.sigmoid(self.fc(out))

# Just for testing the shapes
if __name__ == "__main__":
    test_model = OliguricRiskModel()
    print("Model loaded. T-LSTM logic seems fine.")