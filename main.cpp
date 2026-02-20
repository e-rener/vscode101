#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <climits>

using namespace std;

struct Job {
    vector<int> procTimes; // 3 machines
    int startTime = -1;
    int compTime = -1;
    bool started = false;
};

vector<Job> jobs;
vector<int> originalCompTimes;
int currentTime = 0;
vector<int> machineBusyUntil(3, 0);

int computeMakespan(const vector<int>& sequence, const vector<Job>& jobs) {
    vector<int> mTime(3, 0);
    for (int idx : sequence) {
        int start = mTime[0];
        for (int m = 0; m < 3; m++) {
            start = max(start, mTime[m]);
            mTime[m] = start + jobs[idx].procTimes[m];
        }
    }
    return mTime[2];
}

void computeTimes(const vector<int>& sequence, vector<Job>& jobs) {
    vector<int> mTime(3, 0);
    for (int idx : sequence) {
        int start = mTime[0];
        for (int m = 0; m < 3; m++) {
            start = max(start, mTime[m]);
            mTime[m] = start + jobs[idx].procTimes[m];
        }
        jobs[idx].startTime = start;
        jobs[idx].compTime = mTime[2];
    }
    machineBusyUntil = mTime;
}

vector<int> NEH(const vector<int>& jobList, vector<Job>& jobs) {
    vector<pair<int, int>> totals;
    for (int idx : jobList) {
        int sum = 0;
        for (int p : jobs[idx].procTimes) sum += p;
        totals.push_back({sum, idx});
    }
    sort(totals.rbegin(), totals.rend());
    vector<int> sequence;
    for (auto& p : totals) {
        int job = p.second;
        int bestPos = -1;
        int bestMk = INT_MAX;
        for (size_t pos = 0; pos <= sequence.size(); pos++) {
            vector<int> temp = sequence;
            temp.insert(temp.begin() + pos, job);
            int mk = computeMakespan(temp, jobs);
            if (mk < bestMk) {
                bestMk = mk;
                bestPos = pos;
            }
        }
        sequence.insert(sequence.begin() + bestPos, job);
    }
    return sequence;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <batch_file>" << endl;
        return 1;
    }
    string batchFile = argv[1];
    ifstream fin(batchFile);
    if (!fin) {
        cout << "Cannot open " << batchFile << endl;
        return 1;
    }
    string line;
    getline(fin, line);
    stringstream ss(line);
    int a, b;
    ss >> a;
    bool isFirst = (ss >> b).fail();
    int n, T, numNew;
    if (isFirst) {
        n = a;
        numNew = 0;
        T = 0;
    } else {
        T = a;
        numNew = b;
    }
    vector<Job> newJobs;
    for (int i = 0; i < (isFirst ? n : numNew); i++) {
        getline(fin, line);
        stringstream ss2(line);
        Job j;
        for (int m = 0; m < 3; m++) {
            int p;
            ss2 >> p;
            j.procTimes.push_back(p);
        }
        newJobs.push_back(j);
    }
    fin.close();
    if (!isFirst) {
        ifstream state("state.txt");
        if (!state) {
            cout << "State file missing for non-first batch" << endl;
            return 1;
        }
        state >> currentTime;
        for (int& t : machineBusyUntil) state >> t;
        int origSize;
        state >> origSize;
        originalCompTimes.resize(origSize);
        for (int& c : originalCompTimes) state >> c;
        int jobSize;
        state >> jobSize;
        jobs.resize(jobSize);
        for (Job& j : jobs) {
            for (int& p : j.procTimes) state >> p;
            state >> j.startTime >> j.compTime >> j.started;
        }
        state.close();
        currentTime += T;
        jobs.insert(jobs.end(), newJobs.begin(), newJobs.end());
    } else {
        jobs = newJobs;
    }
    vector<int> pending;
    for (size_t i = 0; i < jobs.size(); i++) {
        if (jobs[i].startTime == -1 || jobs[i].startTime > currentTime) {
            pending.push_back(i);
        }
    }
    vector<int> startedSeq;
    for (size_t i = 0; i < jobs.size(); i++) {
        if (jobs[i].startTime <= currentTime && jobs[i].startTime != -1) {
            startedSeq.push_back(i);
        }
    }
    vector<int> newSequence = startedSeq;
    if (!pending.empty()) {
        vector<int> subSeq = NEH(pending, jobs);
        newSequence.insert(newSequence.end(), subSeq.begin(), subSeq.end());
    }
    vector<Job> tempJobs = jobs;
    computeTimes(newSequence, tempJobs);
    int sumDev = 0;
    for (size_t i = 0; i < originalCompTimes.size(); i++) {
        int newC = tempJobs[i].compTime;
        sumDev += abs(newC - originalCompTimes[i]);
    }
    bool accept = (sumDev <= 10);
    if (accept) {
        jobs = tempJobs;
        for (Job& j : jobs) {
            if (j.startTime <= currentTime) {
                j.started = true;
            }
        }
    }
    if (isFirst) {
        originalCompTimes.resize(jobs.size());
        for (size_t i = 0; i < jobs.size(); i++) {
            originalCompTimes[i] = jobs[i].compTime;
        }
    }
    cout << "Batch: " << batchFile << endl;
    cout << "Current time: " << currentTime << endl;
    cout << "Sequence: ";
    for (int s : newSequence) cout << s << " ";
    cout << endl;
    cout << "Makespan: " << machineBusyUntil[2] << endl;
    if (!isFirst) {
        cout << "Deviations sum: " << sumDev << endl;
        cout << "Accepted: " << (accept ? "Yes" : "No") << endl;
    }
    cout << "Job details:" << endl;
    for (size_t i = 0; i < jobs.size(); i++) {
        cout << "Job " << i << ": start " << jobs[i].startTime << " comp " << jobs[i].compTime << " started " << jobs[i].started << endl;
    }
    ofstream state("state.txt");
    state << currentTime << endl;
    for (int t : machineBusyUntil) state << t << " ";
    state << endl;
    state << originalCompTimes.size() << endl;
    for (int c : originalCompTimes) state << c << " ";
    state << endl;
    state << jobs.size() << endl;
    for (const Job& j : jobs) {
        for (int p : j.procTimes) state << p << " ";
        state << j.startTime << " " << j.compTime << " " << j.started << endl;
    }
    state.close();
    return 0;
}