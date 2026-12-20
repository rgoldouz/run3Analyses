#include "Utils.h"

#include <cmath>
#include <limits>


SolverResult solveNeutrinosChi2(
    const TLorentzVector& lep1,
    const TLorentzVector& lep2,
    const TLorentzVector& jet1,
    const TLorentzVector& jet2,
    double METx, double METy
) {
    SolverResult res;

    if (lep1.P() <= 0.0 || lep2.P() <= 0.0 || jet1.P() <= 0.0 || jet2.P() <= 0.0) {
        return res;
    }

    const double mtop = 172.5;
    const double sigma_top = 20.0;
    const double sigma_met = 40.0;   // normalizes MET residual to dimensionless chi2
    const double beta = 0.05;        // dimensionless regularization on (x / jet.P())^2

    TVector3 dir1 = lep1.Vect().Unit();
    TVector3 dir2 = lep2.Vect().Unit();

    double dphi = std::fabs(TVector2::Phi_mpi_pi(jet1.Phi() - jet2.Phi()));
    double MET = std::sqrt(METx * METx + METy * METy);
    double lambda = std::pow((M_PI - dphi) / M_PI, 2) * std::min(1.0, MET / 200.0);

    double p1_scale = std::max(1.0, jet1.P());
    double p2_scale = std::max(1.0, jet2.P());
    double x1_max = p1_scale * 2.0;
    double x2_max = p2_scale * 2.0;

    auto evalChi2 = [&](double x1, double x2,
                        double& c_m1, double& c_m2, double& c_met, double& c_reg,
                        double& m1, double& m2, double& dmx, double& dmy) {
        TLorentzVector n1(x1 * dir1.X(), x1 * dir1.Y(), x1 * dir1.Z(), x1);
        TLorentzVector n2(x2 * dir2.X(), x2 * dir2.Y(), x2 * dir2.Z(), x2);

        m1 = (jet1 + n1).M();
        m2 = (jet2 + n2).M();

        dmx = METx - (n1.Px() + n2.Px());
        dmy = METy - (n1.Py() + n2.Py());

        c_m1  = std::pow((m1 - mtop) / sigma_top, 2);
        c_m2  = std::pow((m2 - mtop) / sigma_top, 2);
        c_met = lambda * (dmx * dmx + dmy * dmy) / (sigma_met * sigma_met);
        c_reg = beta * (std::pow(x1 / p1_scale, 2) + std::pow(x2 / p2_scale, 2));

        return c_m1 + c_m2 + c_met + c_reg;
    };

    double bestChi2 = std::numeric_limits<double>::max();
    double best_x1 = 0.0, best_x2 = 0.0;
    double c_m1, c_m2, c_met, c_reg, m1, m2, dmx, dmy;

    // --- STEP 1: COARSE SCAN ---
    const double step_coarse = 20.0;
    for (double x1 = 0.0; x1 <= x1_max; x1 += step_coarse) {
        for (double x2 = 0.0; x2 <= x2_max; x2 += step_coarse) {
            double chi2 = evalChi2(x1, x2, c_m1, c_m2, c_met, c_reg, m1, m2, dmx, dmy);
            if (chi2 < bestChi2) {
                bestChi2 = chi2;
                best_x1 = x1;
                best_x2 = x2;
            }
        }
    }

    // --- STEP 2: FINE SCAN ---
    const double step_fine = 5.0;
    const double range = 40.0;
    double x1_lo = std::max(0.0, best_x1 - range);
    double x1_hi = std::min(x1_max, best_x1 + range);
    double x2_lo = std::max(0.0, best_x2 - range);
    double x2_hi = std::min(x2_max, best_x2 + range);

    for (double x1 = x1_lo; x1 <= x1_hi; x1 += step_fine) {
        for (double x2 = x2_lo; x2 <= x2_hi; x2 += step_fine) {
            double chi2 = evalChi2(x1, x2, c_m1, c_m2, c_met, c_reg, m1, m2, dmx, dmy);
            if (chi2 < bestChi2) {
                bestChi2 = chi2;
                best_x1 = x1;
                best_x2 = x2;
            }
        }
    }

    // --- FINALIZE SOLUTION (always evaluated at best_x1, best_x2) ---
    res.chi2 = evalChi2(best_x1, best_x2,
                        res.chi2_m1, res.chi2_m2, res.chi2_met, res.chi2_reg,
                        res.m1, res.m2, res.metResX, res.metResY);

    res.ok = std::isfinite(res.chi2) && (res.chi2 < 1e9);
    res.atEdge = (best_x1 <= 1e-3) || (best_x2 <= 1e-3) ||
                 (best_x1 >= x1_max - step_fine) || (best_x2 >= x2_max - step_fine);

    res.x1 = best_x1;
    res.x2 = best_x2;
    res.lambda = lambda;
    res.dphi = dphi;

    res.nu1.SetPxPyPzE(best_x1 * dir1.X(), best_x1 * dir1.Y(), best_x1 * dir1.Z(), best_x1);
    res.nu2.SetPxPyPzE(best_x2 * dir2.X(), best_x2 * dir2.Y(), best_x2 * dir2.Z(), best_x2);

    return res;
}


TLorentzVector solveBoostedNeutrinoForW(const TLorentzVector& pvis,
                                     const TVector3& jet_dir)
{
    const double MW = 80.2;
    TVector3 n = jet_dir.Unit();

    double dot = pvis.Px()*n.X() + pvis.Py()*n.Y() + pvis.Pz()*n.Z();

    double x = (MW*MW - pvis.M2()) / (2.0 * dot);

    if(x < 0) {
            x = 0;  // protect against unphysical solution
            cout<<"unphysical solution Mw= "<<pvis.M()<<endl;
    }

    TLorentzVector nu;

    double px = x * n.X();
    double py = x * n.Y();
    double pz = x * n.Z();
    double E  = sqrt(px*px + py*py + pz*pz);

    nu.SetPxPyPzE(px,py,pz,E);

    return nu;
}

TLorentzVector solveBoostedNeutrinoForTop(const TLorentzVector& pvis,
                                     const TVector3& jet_dir)
{
    const double MTOP = 172.5;
    TVector3 n = jet_dir.Unit();

    double dot = pvis.Px()*n.X() + pvis.Py()*n.Y() + pvis.Pz()*n.Z();

    double x = (MTOP*MTOP - pvis.M2()) / (2.0 * dot);

    if(x < 0) {
	    x = 0;  // protect against unphysical solution
	    cout<<"unphysical solution MTOP= "<<pvis.M()<<endl;
    }	    

    TLorentzVector nu;

    double px = x * n.X();
    double py = x * n.Y();
    double pz = x * n.Z();
    double E  = sqrt(px*px + py*py + pz*pz);

    nu.SetPxPyPzE(px,py,pz,E);

    return nu;
}

TLorentzVector solveResolvedNeutrino(const TLorentzVector& lep,
                                      double METx,
                                      double METy)
{
    const double MW   = 80.4;	
    double px = METx;
    double py = METy;

    double mu = (MW*MW)/2.0 + lep.Px()*px + lep.Py()*py;

    double a = lep.E()*lep.E() - lep.Pz()*lep.Pz();
    double b = -2.0 * mu * lep.Pz();
    double c = lep.E()*lep.E()*(px*px + py*py) - mu*mu;

    double discriminant = b*b - 4*a*c;

    double pz;

    if(discriminant >= 0)
    {
        double sol1 = (-b + sqrt(discriminant))/(2*a);
        double sol2 = (-b - sqrt(discriminant))/(2*a);

        if(fabs(sol1) < fabs(sol2))
            pz = sol1;
        else
            pz = sol2;
    }
    else
    {
        // complex solution → take real part
        pz = -b/(2*a);
    }

    double E = sqrt(px*px + py*py + pz*pz);

    TLorentzVector nu;
    nu.SetPxPyPzE(px,py,pz,E);

    return nu;
}


bool solveNeutrinosApprox(
    const TVector3& dir1,
    const TVector3& dir2,
    double METx, double METy,
    TLorentzVector& nu1,
    TLorentzVector& nu2
) {
    const double eps = 1e-6;

    // Matrix elements
    double a11 = dir1.X();
    double a12 = dir2.X();
    double a21 = dir1.Y();
    double a22 = dir2.Y();

    double det = a11*a22 - a12*a21;

    double x1 = 0.0, x2 = 0.0;

    if (fabs(det) > eps) {
        // --- Exact solution ---
        x1 = ( METx*a22 - METy*a12) / det;
        x2 = (-METx*a21 + METy*a11) / det;
    }

    // --- Enforce positivity ---
    x1 = std::max(0.0, x1);
    x2 = std::max(0.0, x2);

    // --- Build neutrinos ---
    nu1.SetPxPyPzE(
        x1 * dir1.X(),
        x1 * dir1.Y(),
        x1 * dir1.Z(),
        x1 // massless: E = |p|
    );

    nu2.SetPxPyPzE(
        x2 * dir2.X(),
        x2 * dir2.Y(),
        x2 * dir2.Z(),
        x2
    );

    // --- Optional: compute MET residual ---
    double recoMETx = nu1.Px() + nu2.Px();
    double recoMETy = nu1.Py() + nu2.Py();

    double dMETx = METx - recoMETx;
    double dMETy = METy - recoMETy;

    double residual = std::sqrt(dMETx*dMETx + dMETy*dMETy);

    // You can tune this cut
    if (residual > 100.0) {
        // very bad solution → reject if you want
        // return false;
    }

    return true;
}


bool reconstructNeutrinos(
    const TVector3& jet1_dir,
    const TVector3& jet2_dir,
    double METx,
    double METy,
    TLorentzVector& nu1,
    TLorentzVector& nu2)
{

    // Unit vectors along the jets
    TVector3 n1 = jet1_dir.Unit();
    TVector3 n2 = jet2_dir.Unit();

    double n1x = n1.X();
    double n1y = n1.Y();

    double n2x = n2.X();
    double n2y = n2.Y();

    // Solve the linear system
    double det = n1x*n2y - n1y*n2x;

    if(fabs(det) < 1e-6){
        // directions nearly parallel → no stable solution
        return false;
    }

    double x1 = ( METx*n2y - METy*n2x ) / det;
    double x2 = (-METx*n1y + METy*n1x ) / det;

    if(x1 < 0 || x2 < 0){
    // fallback solution
      x1 = METx*n1x + METy*n1y;
      x2 = METx*n2x + METy*n2y;
  
      x1 = std::max(0.0, x1);
      x2 = std::max(0.0, x2);	    
    }

    // Neutrino 3-momenta
    TVector3 pnu1 = x1 * n1;
    TVector3 pnu2 = x2 * n2;

    // Massless neutrino energy
    double E1 = pnu1.Mag();
    double E2 = pnu2.Mag();

    nu1.SetPxPyPzE(pnu1.X(), pnu1.Y(), pnu1.Z(), E1);
    nu2.SetPxPyPzE(pnu2.X(), pnu2.Y(), pnu2.Z(), E2);

    return true;
}

int getIndex(std::vector<TString> words, std::string target) {
    auto it = std::find(words.begin(), words.end(), target);
    int index=0;
    if (it != words.end()) {
        index = std::distance(words.begin(), it);
    } else {
        std::cout << "Not found" << std::endl;
    }
    return index;
}

int getVecPos(std::vector<TString> vec, string element){
    int i;
    for(i = 0; i < vec.size(); i++){
      if(vec[i] == element) break;
    }
    if(i == vec.size()){
        std::cout<<"No such element as "<<element<<" found. Please enter again: ";
        std::cin>>element;
        i = getVecPos(vec, element);
    }
    return i;
}

double dR(double eta1, double phi1, double eta2, double phi2){
    double dphi = phi2 - phi1;
    double deta = eta2 - eta1;
    static const double pi = TMath::Pi();
    dphi = TMath::Abs( TMath::Abs(dphi) - pi ) - pi;
    return TMath::Sqrt( dphi*dphi + deta*deta );
}

void displayProgress(long current, long max){
  using std::cerr;
  if (max<1000) return;
  if (current%(max/100)!=0 && current<max-1) return;

  int width = 52; // Hope the terminal is at least that wide.
  int barWidth = width - 2;
  cerr << "\x1B[2K"; // Clear line
  cerr << "\x1B[2000D"; // Cursor left
  cerr << '[';
  for(int i=0 ; i<barWidth ; ++i){ if(i<barWidth*current/max){ cerr << '=' ; }else{ cerr << ' ' ; } }
  cerr << ']';
  cerr << " " << Form("%8d/%8d (%5.2f%%)", (int)current, (int)max, 100.0*current/max) ;
  cerr.flush();
}

Double_t deltaPhi(Double_t phi1, Double_t phi2) {
  Double_t dPhi = phi1 - phi2;
  if (dPhi > TMath::Pi()) dPhi -= 2.*TMath::Pi();
  if (dPhi < -TMath::Pi()) dPhi += 2.*TMath::Pi();
  return dPhi;
}


Double_t deltaR(Double_t eta1, Double_t phi1, Double_t eta2, Double_t phi2) {
  Double_t dEta, dPhi ;
  dEta = eta1 - eta2;
  dPhi = deltaPhi(phi1, phi2);
  return sqrt(dEta*dEta+dPhi*dPhi);
}

int signnum_typical(double x) {
  if (x > 0.0) return 1;
  if (x < 0.0) return -1;
  return 0;
}

bool ComparePtLep(lepton_candidate *a, lepton_candidate *b) { return a->pt_ > b->pt_; }
bool ComparePtJet(jet_candidate *a, jet_candidate *b) { return a->pt_ > b->pt_; }
bool CompareMassJet(jet_candidate *a, jet_candidate *b) { return a->mass_ > b->mass_; }
std::vector<bool> parsePhotonVIDCuts(int bitMap, int cutLevel){
    //    *         | Int_t VID compressed bitmap (MinPtCut,PhoSCEtaMultiRangeCut,PhoSingleTowerHadOverEmCut,PhoFull5x5SigmaIEtaIEtaCut,PhoAnyPFIsoWithEACut,PhoAnyPFIsoWithEAAndQuadScalingCut,PhoAnyPFIsoWithEACut), 2 bits per cut*

    bool passHoverE  = (bitMap>>4&3)  >= cutLevel;
    bool passSIEIE   = (bitMap>>6&3)  >= cutLevel;
    bool passChIso   = (bitMap>>8&3)  >= cutLevel;
    bool passNeuIso  = (bitMap>>10&3) >= cutLevel;
    bool passPhoIso  = (bitMap>>12&3) >= cutLevel;


    bool passID = passHoverE && passSIEIE && passChIso && passNeuIso && passPhoIso;

    std::vector<bool> cuts;
    cuts.push_back(passID);
    cuts.push_back(passHoverE);
    cuts.push_back(passSIEIE);
    cuts.push_back(passChIso);
    cuts.push_back(passNeuIso);
    cuts.push_back(passPhoIso);

    return cuts;

}

/*
float scale_factor( TH2F* h, float X, float Y , TString uncert){
  int NbinsX=h->GetXaxis()->GetNbins();
  int NbinsY=h->GetYaxis()->GetNbins();
  float x_min=h->GetXaxis()->GetBinLowEdge(1);
  float x_max=h->GetXaxis()->GetBinLowEdge(NbinsX)+h->GetXaxis()->GetBinWidth(NbinsX);
  float y_min=h->GetYaxis()->GetBinLowEdge(1);
  float y_max=h->GetYaxis()->GetBinLowEdge(NbinsY)+h->GetYaxis()->GetBinWidth(NbinsY);
  TAxis *Xaxis = h->GetXaxis();
  TAxis *Yaxis = h->GetYaxis();
  Int_t binx=1;
  Int_t biny=1;
  if(x_min < X && X < x_max) binx = Xaxis->FindBin(X);
  else binx= (X<=x_min) ? 1 : NbinsX ;
  if(y_min < Y && Y < y_max) biny = Yaxis->FindBin(Y);
  else biny= (Y<=y_min) ? 1 : NbinsY ;
  if(uncert=="up") return (h->GetBinContent(binx, biny)+h->GetBinError(binx, biny));
  else if(uncert=="down") return (h->GetBinContent(binx, biny)-h->GetBinError(binx, biny));
  else return  h->GetBinContent(binx, biny);
}
*/
float scale_factor1D(TH1F* h, float X, TString uncert) {
  if (!h || std::isnan(X)) return 1.0f;

  const TAxis* Xaxis = h->GetXaxis();
  const int NbinsX = Xaxis->GetNbins();

  // FindBin returns 0 for underflow and NbinsX + 1 for overflow;
  // clamping to [1, NbinsX] maps out-of-range values to the first/last bin.
  const int binx = std::max(1, std::min(Xaxis->FindBin(X), NbinsX));

  const float val = h->GetBinContent(binx);
  const float err = h->GetBinError(binx);

  if (uncert == "up")   return val + err;
  if (uncert == "down") return val - err;
  return val; // "central"
}

float scale_factor( TH2F* h, float X, float Y , TString uncert, bool eff=false, bool out=false){
  int NbinsX=h->GetXaxis()->GetNbins();
  int NbinsY=h->GetYaxis()->GetNbins();
  float x_min=h->GetXaxis()->GetBinLowEdge(1);
  float x_max=h->GetXaxis()->GetBinLowEdge(NbinsX)+h->GetXaxis()->GetBinWidth(NbinsX);
  float y_min=h->GetYaxis()->GetBinLowEdge(1);
  float y_max=h->GetYaxis()->GetBinLowEdge(NbinsY)+h->GetYaxis()->GetBinWidth(NbinsY);
  TAxis *Xaxis = h->GetXaxis();
  TAxis *Yaxis = h->GetYaxis();
  Int_t binx=1;
  Int_t biny=1;
  if(x_min < X && X < x_max) binx = Xaxis->FindBin(X);
  else binx= (X<=x_min) ? 1 : NbinsX ;
  if(y_min < Y && Y < y_max) biny = Yaxis->FindBin(Y);
  else biny= (Y<=y_min) ? 1 : NbinsY ;
  if(uncert=="up") return (h->GetBinContent(binx, biny)+h->GetBinError(binx, biny));
  if(uncert=="down") return (h->GetBinContent(binx, biny)-h->GetBinError(binx, biny));
  if(uncert=="central") return  h->GetBinContent(binx, biny);
}

float topPt(float pt){
  return (0.973 - (0.000134 * pt) + (0.103 * exp(pt * (-0.0118))));
}

TLorentzVector Wneutrino(double MET, double METphi, double leptonPT, double leptonEta, double leptonPhi) {
  double mW=80.4;
  double neutrinoPX=0;
  double neutrinoPY=0;
  double neutrinoPZ=0;
  TLorentzVector lepton;
  lepton.SetPtEtaPhiM(leptonPT, leptonEta, leptonPhi, 0);
  double leptonPZ=lepton.Pz();
  double mu=(std::pow(mW,2)/2)+std::cos(deltaPhi(METphi,leptonPhi))*MET*leptonPT;
  double determinant = (std::pow(mu,2)*std::pow(leptonPZ,2)/std::pow(leptonPT,4))-(std::pow(MET,2)*(std::pow(leptonPT,2)+std::pow(leptonPZ,2))-std::pow(mu,2))/std::pow(leptonPT,2);
  if (determinant<0){
    MET=(1.+std::cos(deltaPhi(METphi,leptonPhi)))*std::pow(mW,2)/(2*leptonPT*std::pow(std::sin(deltaPhi(METphi,leptonPhi)),2));
    mu=(std::pow(mW,2)/2)+std::cos(deltaPhi(METphi,leptonPhi))*MET*leptonPT;
    determinant=0.;
  }
  double neutrinoPZplus=(mu*leptonPZ/std::pow(leptonPT,2))+std::sqrt(determinant);
  double neutrinoPZminus=(mu*leptonPZ/std::pow(leptonPT,2))-std::sqrt(determinant);
  neutrinoPZ=neutrinoPZminus;
  if(std::fabs(neutrinoPZplus)<std::fabs(neutrinoPZminus)){
    neutrinoPZ=neutrinoPZplus;
  }
  neutrinoPX=MET*std::cos(METphi);
  neutrinoPY=MET*std::sin(METphi);
  TLorentzVector neutrino;
  neutrino.SetPxPyPzE(neutrinoPX,neutrinoPY,neutrinoPZ,std::sqrt(std::pow(neutrinoPX,2)+std::pow(neutrinoPY,2)+std::pow(neutrinoPZ,2)));
  return  neutrino;
}

int vInd(const std::map<TString, std::tuple<int, int, const double*>>& V,
         const TString& name)
{
    auto it = V.find(name);

    if (it == V.end()) {
        std::cerr << "ERROR: Variable '" << name << "' not found in the variable map." 
                  << std::endl;
        return -1;
    }

    return std::get<0>(it->second);
}


bool passAK4PuppiJetID(float neHEF,
                       float neEmEF,
                       int nConstituents,
                       float chHEF,
                       int chMultiplicity,
                       float muEF,
                       float chEmEF)
{
    // Standard Tight Jet ID criteria
    bool passTight = (neHEF < 0.90f) &&
                     (neEmEF < 0.90f) &&
                     (nConstituents > 1) &&
                     (chHEF > 0.01f) &&
                     (chMultiplicity > 0) &&
		     (muEF < 0.80f) && 
		     (chEmEF < 0.80f);

    if (!passTight) return false;
    return true;
}

bool isLastCopy(int statusFlags){
    return statusFlags & (1 << 13);
}
void resetVecInt(std::vector<int> &K){
  for (size_t i=0;i<K.size();++i){
    K[i]=-1;
  }
}

void resetVecIntofInt(std::vector<std::vector<int>> &K){
  for (size_t i=0;i<K.size();++i){
    for (size_t j=0;j<K[i].size();++j){
      K[i][j]=-1;
    }
  }
}

void resetVecFloat(std::vector<float> &K){
  for (size_t i=0;i<K.size();++i){
    K[i]=0;
  }
}

void resetVecFloatOfFloat(std::vector<std::vector<float>> &K){
  for (size_t i=0;i<K.size();++i){
    for (size_t j=0;j<K[i].size();++j){
      K[i][j]=0;
    }
  }
}
