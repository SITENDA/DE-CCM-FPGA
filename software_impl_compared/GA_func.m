function [gbest,gbestval,fitcount]= GA_func(fhd,Dimension,Particle_Number,Max_Gen,VRmin,VRmax,varargin)
%
% Copyright (c) 2015, Yarpiz (www.yarpiz.com)
% All rights reserved. Please read the "license.txt" for license terms.
%
% Project Code: YPEA101
% Project Title: Implementation of Real-Coded Genetic Algorithm in MATLAB
% Publisher: Yarpiz (www.yarpiz.com)
% 
% Developer: S. Mostapha Kalami Heris (Member of Yarpiz Team)
% 
% Contact Info: sm.kalami@gmail.com, info@yarpiz.com
%

%% Problem Definition

% [down,up,dim]=test_functions_range(FN); % Text function range
% Simple Bound of Search dimension
nd=Dimension;
if size(VRmin,2)==1
    lb=VRmin;
    ub=VRmax;
else
    lb=VRmin;
    ub=VRmax;
end


% CostFunction=@(x) Sphere(x);     % Cost Function

nVar=Dimension;             % Number of Decision Variables

VarSize=[1 nVar];   % Decision Variables Matrix Size

VarMin=lb;         % Lower Bound of Variables
VarMax= ub;         % Upper Bound of Variables


%% GA Parameters

MaxIt=Max_Gen;     % Maximum Number of Iterations

nPop=Particle_Number;       % Population Size

pc=0.7;                 % Crossover Percentage
nc=2*round(pc*nPop/2);  % Number of Offsprings (also Parnets)
gamma=0.4;              % Extra Range Factor for Crossover

pm=0.3;                 % Mutation Percentage
nm=round(pm*nPop);      % Number of Mutants
mu=0.1;         % Mutation Rate

% ANSWER=questdlg('Choose selection method:','Genetic Algorith',...
%     'Roulette Wheel','Tournament','Random','Roulette Wheel');
% 
% UseRouletteWheelSelection=strcmp(ANSWER,'Roulette Wheel');
% UseTournamentSelection=strcmp(ANSWER,'Tournament');
% UseRandomSelection=strcmp(ANSWER,'Random');

% if UseRouletteWheelSelection
%     beta=8; % Selection Pressure
% end
% 
% if UseTournamentSelection
%     TournamentSize=3;   % Tournamnet Size
% end

% pause(0.01); % Due to a bug in older versions of MATLAB

%% Initialization

empty_individual.Position=[];
empty_individual.Cost=[];

pop=repmat(empty_individual,nPop,1);

for i=1:nPop
    
    % Initialize Position
    pop(i).Position=unifrnd(VarMin,VarMax,VarSize);
    
    % Evaluation
%     pop(i).Cost=CostFunction(pop(i).Position);
%     pop(i).Cost = test_functions(pop(i).Position,FN,dim);
    [pop(i).Cost,IND] = min(feval(fhd,pop(i).Position',varargin{:}));
end

% Sort Population
Costs=[pop.Cost];
[Costs, SortOrder]=sort(Costs);
pop=pop(SortOrder);

% Store Best Solution
BestSol=pop(1);

% Array to Hold Best Cost Values
BestCost=zeros(MaxIt,1);

% Store Cost
WorstCost=pop(end).Cost;

%% Main Loop
count=1;
value_GA(count)=BestSol.Cost;
for it=2:MaxIt
    count=count+1;
    % Calculate Selection Probabilities
%     if UseRouletteWheelSelection
%         P=exp(-beta*Costs/WorstCost);
%         P=P/sum(P);
%     end
    
    % Crossover
    popc=repmat(empty_individual,nc/2,2);
    for k=1:nc/2
        
        % Select Parents Indices
%         if UseRouletteWheelSelection
%             i1=RouletteWheelSelection(P);
%             i2=RouletteWheelSelection(P);
%         end
%         if UseTournamentSelection
%             i1=TournamentSelection(pop,TournamentSize);
%             i2=TournamentSelection(pop,TournamentSize);
%         end
%         if UseRandomSelection
            i1=randi([1 nPop]);
            i2=randi([1 nPop]);
%         end

        % Select Parents
        p1=pop(i1);
        p2=pop(i2);
        
        % Apply Crossover
        [popc(k,1).Position, popc(k,2).Position]=Crossover(p1.Position,p2.Position,gamma,VarMin,VarMax);
        
        % Evaluate Offsprings
%         popc(k,1).Cost=CostFunction(popc(k,1).Position);
%         popc(k,2).Cost=CostFunction(popc(k,2).Position);
        [popc(k,1).Cost,IND] = min(feval(fhd,popc(k,1).Position',varargin{:}));
        [popc(k,2).Cost,IND] = min(feval(fhd,popc(k,2).Position',varargin{:}));
%         popc(k,1).Cost=test_functions(popc(k,1).Position,FN,dim);
%         popc(k,2).Cost=test_functions(popc(k,2).Position,FN,dim);
        
        
    end
    popc=popc(:);
    
    
    % Mutation
    popm=repmat(empty_individual,nm,1);
    for k=1:nm
        
        % Select Parent
        i=randi([1 nPop]);
        p=pop(i);
        
        % Apply Mutation
        popm(k).Position=Mutate(p.Position,mu,VarMin,VarMax);
        
        % Evaluate Mutant
%         popm(k).Cost=CostFunction(popm(k).Position);
%         popm(k).Cost=test_functions(popm(k).Position,FN,dim);
        [popm(k).Cost,IND] = min(feval(fhd,popm(k).Position',varargin{:}));
    end
    
    % Create Merged Population
    pop=[pop
         popc
         popm]; %#ok
     
    % Sort Population
    Costs=[pop.Cost];
    [Costs, SortOrder]=sort(Costs);
    pop=pop(SortOrder);
    
    % Update Worst Cost
    WorstCost=max(WorstCost,pop(end).Cost);
    
    % Truncation
    pop=pop(1:nPop);
    Costs=Costs(1:nPop);
    
    % Store Best Solution Ever Found
    BestSol=pop(1);
    
    % Store Best Cost Ever Found
%     BestCost(it)=BestSol.Cost;
    
    % Show Iteration Information
%     disp(['Iteration ' num2str(it) ': Best Cost = ' num2str(BestCost(it))]);
    value_GA(count)=BestSol.Cost;
    gbest = BestSol.Position;
    gbestval = BestSol.Cost;
end
disp(strcat('cfo_value_GA : Total number of iterations=',num2str(count)));
save('GA.mat','value_GA');
% %% Results
% 
% figure;
% semilogy(BestCost,'LineWidth',2);
% % plot(BestCost,'LineWidth',2);
% xlabel('Iteration');
% ylabel('Cost');
% grid on;

end
function [y1, y2]=Crossover(x1,x2,gamma,VarMin,VarMax)

    alpha=unifrnd(-gamma,1+gamma,size(x1));
    
    y1=alpha.*x1+(1-alpha).*x2;
    y2=alpha.*x2+(1-alpha).*x1;
    
    y1=max(y1,VarMin);
    y1=min(y1,VarMax);
    
    y2=max(y2,VarMin);
    y2=min(y2,VarMax);

end
function y=Mutate(x,mu,VarMin,VarMax)

    nVar=numel(x);
    
    nmu=ceil(mu*nVar);
    
    j=randsample(nVar,nmu);
    
    sigma=0.1*(VarMax-VarMin);
    
    y=x;

    y(j)=x(j)+sigma*randn([1,size(j)]);

    y=max(y,VarMin);
    y=min(y,VarMax);

end