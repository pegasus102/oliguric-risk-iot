import torch
import torch.nn as nn
import torch.optim as optim
from model import OliguricRiskModel
from data_utils import make_fake_clinical_data

def run_training():
    # 1. Get the simulated data from my data_utils script
    df = make_fake_clinical_data(num_samples=1000)
    
    # 2. Convert to tensors. 
    # Using float32 because it's standard for PyTorch on a laptop/CPU
    features = torch.tensor(df[['bpm', 'temp', 'flow_rate']].values, dtype=torch.float32).unsqueeze(0)
    delta_ts = torch.tensor(df['delta_t'].values, dtype=torch.float32).unsqueeze(0)
    labels = torch.tensor(df['target'].values, dtype=torch.float32).unsqueeze(0)

    # 3. Setup the model
    # Siddharth's note: stick to a small hidden size (64) so it doesn't overfit
    model = OliguricRiskModel(input_dim=3, hidden_dim=64)
    criterion = nn.BCELoss() # Binary Cross Entropy for the risk (0 or 1)
    optimizer = optim.Adam(model.parameters(), lr=0.001)

    print("Starting a quick training loop to check for bugs...")

    # 4. A very basic loop (just 10 epochs to show it works)
    model.train()
    for epoch in range(10):
        optimizer.zero_grad()
        
        # Forward pass: giving the model the data and the time-gaps
        output = model(features, delta_ts)
        
        # Checking risk probability against the actual 'target'
        loss = criterion(output.squeeze(), labels.squeeze())
        
        loss.backward()
        optimizer.step()
        
        if epoch % 2 == 0:
            print(f"Epoch {epoch}: Loss = {loss.item():.4f}")

    print("Training test complete. Model logic is stable.")

if __name__ == "__main__":
    # Checking for CUDA just in case, though CPU is fine for this size
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Running on: {device}")
    run_training()